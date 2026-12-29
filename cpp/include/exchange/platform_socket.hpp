#pragma once

// Minimal socket-layer abstraction so tcp_server.cpp is identical on POSIX
// (Linux/macOS/WSL2, incl. the Docker submission image) and on Windows
// (MSVC and MinGW-w64, both of which define _WIN32 and use Winsock2).
//
// Windows rules honoured here:
// - WIN32_LEAN_AND_MEAN / NOMINMAX must be defined before any Windows header
//   (otherwise windows.h macros break std::min/std::max used elsewhere).
// - Winsock requires a one-time WSAStartup()/WSACleanup() pair.
// - SOCKET is not int; INVALID_SOCKET is the sentinel; closesocket() closes.
// - WSAPoll() is the poll(2) equivalent (same pollfd layout).
// - There is no MSG_NOSIGNAL / SIGPIPE on Windows: sending to a closed peer
//   fails with WSAEPIPE/WSAECONNRESET instead of terminating the process.

#include <cerrno>
#include <cstdint>

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>

namespace exchange::platform {

using socket_t = SOCKET;
inline constexpr socket_t invalid_socket = static_cast<socket_t>(INVALID_SOCKET);

inline bool socket_close_ok(socket_t sock) {
    return ::closesocket(sock) == 0;
}

inline bool socket_is_valid(socket_t sock) {
    return sock != invalid_socket;
}

// Returns poll() result (>=0 on success, -1 on hard error). Retriable
// interruption is reported via last_error_was_intr()/last_socket_error and
// should be retried by the caller, mirroring errno == EINTR on POSIX.
inline int poll_compat(pollfd* fds, unsigned long nfds, int timeout_ms) {
    return ::WSAPoll(fds, nfds, timeout_ms);
}

inline int last_socket_error() {
    return ::WSAGetLastError();
}

inline bool last_error_was_intr(int error) {
    return error == WSAEINTR || error == WSAECONNABORTED;
}

inline bool send_failed_is_fatal(int error) {
    (void)error;
    return true;  // any Winsock send error ends this connection's usefulness
}

// RAII Winsock initialisation. Construct at most once (server entry point).
struct SocketRuntime {
    SocketRuntime() {
        WSADATA data{};
        const int rc = ::WSAStartup(MAKEWORD(2, 2), &data);
        ready_ = (rc == 0);
    }
    ~SocketRuntime() {
        if (ready_) ::WSACleanup();
    }
    SocketRuntime(const SocketRuntime&) = delete;
    SocketRuntime& operator=(const SocketRuntime&) = delete;
    bool ready() const { return ready_; }

private:
    bool ready_ = false;
};

}  // namespace exchange::platform

#else  // POSIX (Linux, macOS, WSL2)

#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

namespace exchange::platform {

using socket_t = int;
inline constexpr socket_t invalid_socket = -1;

inline bool socket_close_ok(socket_t sock) {
    return ::close(sock) == 0;
}

inline bool socket_is_valid(socket_t sock) {
    return sock != invalid_socket;
}

inline int poll_compat(pollfd* fds, unsigned long nfds, int timeout_ms) {
    return ::poll(fds, nfds, timeout_ms);
}

inline int last_socket_error() {
    return errno;
}

inline bool last_error_was_intr(int error) {
    return error == EINTR;
}

inline bool send_failed_is_fatal(int error) {
    // EINTR is retried inside send_all; anything else is fatal for the peer.
    return error != EINTR;
}

struct SocketRuntime {
    bool ready() const { return true; }
};

}  // namespace exchange::platform

#endif
