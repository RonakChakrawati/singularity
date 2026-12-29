#include "tcp_server.hpp"

#include "exchange/platform_socket.hpp"
#include "exchange/protocol.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <map>
#include <set>
#include <vector>

#ifndef _WIN32
#include <csignal>
#endif

namespace {

using exchange::platform::socket_t;

struct Client {
    socket_t fd = exchange::platform::invalid_socket;
    int connection_id = 0;
    std::string buffer;
    bool discarding_oversized = false;
};

void log_socket_error(const char* what) {
#ifndef _WIN32
    std::perror(what);
#else
    std::cerr << what << " failed: Winsock error "
              << exchange::platform::last_socket_error() << '\n';
#endif
}

bool send_all(socket_t fd, const std::string& text) {
    std::size_t sent = 0;
    while (sent < text.size()) {
        const std::size_t remaining = text.size() - sent;
#ifndef _WIN32
        const ssize_t result = ::send(fd, text.data() + sent, remaining, MSG_NOSIGNAL);
        if (result > 0) {
            sent += static_cast<std::size_t>(result);
            continue;
        }
        if (result < 0 && errno == EINTR) continue;
        return false;
#else
        // Winsock: no MSG_NOSIGNAL/SIGPIPE; length is int. Our batches are
        // far below INT_MAX, so the truncation guard is defensive only.
        const int chunk = remaining > 0x3fffffffU
                              ? 0x3fffffff
                              : static_cast<int>(remaining);
        const int result = ::send(fd, text.data() + sent, chunk, 0);
        if (result > 0) {
            sent += static_cast<std::size_t>(result);
            continue;
        }
        if (result == 0) return false;  // orderly shutdown by peer
        const int error = exchange::platform::last_socket_error();
        if (exchange::platform::last_error_was_intr(error)) continue;
        (void)exchange::platform::send_failed_is_fatal(error);
        return false;
#endif
    }
    return true;
}

// Sends to every recipient; returns the connection_ids whose send failed so
// the caller removes exactly those clients (never the sender by default).
std::vector<int> send_batch(const exchange::ResponseBatch& batch,
                            const std::vector<Client>& clients) {
    std::map<int, socket_t> descriptors;
    for (const Client& client : clients) descriptors[client.connection_id] = client.fd;
    std::vector<int> failed;
    for (const auto& [connection_id, text] : batch) {
        auto descriptor = descriptors.find(connection_id);
        if (descriptor != descriptors.end() && !send_all(descriptor->second, text)) {
            failed.push_back(connection_id);
        }
    }
    return failed;
}

}  // namespace

void run_tcp_server(int port) {
#ifndef _WIN32
    std::signal(SIGPIPE, SIG_IGN);
#endif
    // Windows/MinGW: initialises Winsock2 for the process lifetime.
    exchange::platform::SocketRuntime runtime;
    if (!runtime.ready()) {
        log_socket_error("WSAStartup");
        return;
    }

    const socket_t server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (!exchange::platform::socket_is_valid(server_fd)) {
        log_socket_error("socket");
        return;
    }

    int reuse = 1;
    if (::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR,
                     reinterpret_cast<const char*>(&reuse), sizeof(reuse)) < 0) {
        log_socket_error("setsockopt");
        exchange::platform::socket_close_ok(server_fd);
        return;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
#ifndef _WIN32
    address.sin_addr.s_addr = htonl(INADDR_ANY);
#else
    address.sin_addr.s_addr = htonl(INADDR_ANY);
#endif
    address.sin_port = htons(static_cast<std::uint16_t>(port));
    if (::bind(server_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        log_socket_error("bind");
        exchange::platform::socket_close_ok(server_fd);
        return;
    }
    if (::listen(server_fd, 16) < 0) {
        log_socket_error("listen");
        exchange::platform::socket_close_ok(server_fd);
        return;
    }

    std::cerr << "Exchange listening on port " << port << '\n';
    exchange::ProtocolHandler protocol;
    std::vector<Client> clients;
    int next_connection_id = 1;

    while (true) {
        std::vector<pollfd> descriptors;
        descriptors.push_back({server_fd, POLLIN, 0});
        for (const Client& client : clients) {
            descriptors.push_back({client.fd, POLLIN, 0});
        }

        const int ready = exchange::platform::poll_compat(
            descriptors.data(), static_cast<unsigned long>(descriptors.size()), -1);
        if (ready < 0) {
            if (exchange::platform::last_error_was_intr(
                    exchange::platform::last_socket_error())) {
                continue;
            }
            log_socket_error("poll");
            break;
        }

        const std::size_t polled_clients = clients.size();
        if ((descriptors[0].revents & POLLIN) != 0) {
            const socket_t client_fd = ::accept(server_fd, nullptr, nullptr);
            if (exchange::platform::socket_is_valid(client_fd)) {
                const int connection_id = next_connection_id++;
                clients.push_back(Client{client_fd, connection_id, {}});
                protocol.add_connection(connection_id);
                std::cerr << "Client connected: " << connection_id << '\n';
            }
        }

        // Removals are deferred to a sweep after this poll round so that a
        // failed send to one recipient never removes the sender (or shifts
        // indices mid-iteration).
        std::set<int> dead;
        auto deliver = [&](const exchange::ResponseBatch& batch) {
            for (int id : send_batch(batch, clients)) dead.insert(id);
        };

        for (int index = static_cast<int>(polled_clients) - 1; index >= 0; --index) {
            const int connection_id = clients[index].connection_id;
            if (dead.count(connection_id) > 0) continue;

            const short events = descriptors[static_cast<std::size_t>(index) + 1].revents;
            bool peer_gone = (events & (POLLERR | POLLHUP | POLLNVAL)) != 0;

            if (!peer_gone && (events & POLLIN) != 0) {
                char buffer[4096];
#ifndef _WIN32
                const ssize_t received = ::recv(clients[index].fd, buffer,
                                                sizeof(buffer), 0);
#else
                const int received = ::recv(clients[index].fd, buffer,
                                            static_cast<int>(sizeof(buffer)), 0);
#endif
                if (received <= 0) {
                    peer_gone = true;
                } else {
                    clients[index].buffer.append(buffer,
                                                 static_cast<std::size_t>(received));
                    while (true) {
                        const std::size_t newline = clients[index].buffer.find('\n');
                        if (newline == std::string::npos) {
                            // No complete line yet. Only cap memory: once the
                            // partial line exceeds the transport limit, drop
                            // its bytes but stay silent until the newline
                            // arrives — a line is answered exactly once, when
                            // complete (ME-27/ME-28: never emit error early).
                            if (!clients[index].discarding_oversized &&
                                clients[index].buffer.size() >= 4096) {
                                clients[index].discarding_oversized = true;
                            }
                            if (clients[index].discarding_oversized) {
                                clients[index].buffer.clear();
                            }
                            break;
                        }
                        std::string line = clients[index].buffer.substr(0, newline);
                        clients[index].buffer.erase(0, newline + 1);
                        // Valid iff content < 4096 bytes (4096 incl. newline);
                        // protocol layer re-judges identically (ME-28).
                        const bool oversized =
                            clients[index].discarding_oversized ||
                            line.size() >= 4096;
                        clients[index].discarding_oversized = false;
                        if (!line.empty() && line.back() == '\r') line.pop_back();

                        if (oversized) {
                            // Exactly one error + book_update for the whole
                            // oversized line, delivered at its newline.
                            deliver(protocol.handle_line(std::string(4096, ' '),
                                                         connection_id));
                        } else {
                            deliver(protocol.handle_line(line, connection_id));
                        }
                        if (dead.count(connection_id) > 0) break;
                    }
                }
            }

            if (peer_gone) dead.insert(connection_id);
        }

        if (!dead.empty()) {
            std::vector<Client> survivors;
            survivors.reserve(clients.size());
            for (auto& client : clients) {
                if (dead.count(client.connection_id) > 0) {
                    std::cerr << "Client disconnected: " << client.connection_id << '\n';
                    protocol.remove_connection(client.connection_id);
                    exchange::platform::socket_close_ok(client.fd);
                } else {
                    survivors.push_back(std::move(client));
                }
            }
            clients = std::move(survivors);
        }
    }

    for (const Client& client : clients) exchange::platform::socket_close_ok(client.fd);
    exchange::platform::socket_close_ok(server_fd);
}
