#include "tcp_server.hpp"

#include "exchange/protocol.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <csignal>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <map>
#include <poll.h>
#include <set>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>

namespace {

struct Client {
    int fd = -1;
    int connection_id = 0;
    std::string buffer;
    bool discarding_oversized = false;
};

bool send_all(int fd, const std::string& text) {
    std::size_t sent = 0;
    while (sent < text.size()) {
        const ssize_t result = ::send(fd, text.data() + sent,
                                      text.size() - sent, MSG_NOSIGNAL);
        if (result > 0) {
            sent += static_cast<std::size_t>(result);
            continue;
        }
        if (result < 0 && errno == EINTR) continue;
        return false;
    }
    return true;
}

// Sends to every recipient; returns the connection_ids whose send failed so
// the caller removes exactly those clients (never the sender by default).
std::vector<int> send_batch(const exchange::ResponseBatch& batch,
                            const std::vector<Client>& clients) {
    std::map<int, int> descriptors;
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
    std::signal(SIGPIPE, SIG_IGN);

    const int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::perror("socket");
        return;
    }

    int reuse = 1;
    if (::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        std::perror("setsockopt");
        ::close(server_fd);
        return;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<std::uint16_t>(port));
    if (::bind(server_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        std::perror("bind");
        ::close(server_fd);
        return;
    }
    if (::listen(server_fd, 16) < 0) {
        std::perror("listen");
        ::close(server_fd);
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

        const int ready = ::poll(descriptors.data(), descriptors.size(), -1);
        if (ready < 0) {
            if (errno == EINTR) continue;
            std::perror("poll");
            break;
        }

        const std::size_t polled_clients = clients.size();
        if ((descriptors[0].revents & POLLIN) != 0) {
            const int client_fd = ::accept(server_fd, nullptr, nullptr);
            if (client_fd >= 0) {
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

            const short events = descriptors[index + 1].revents;
            bool peer_gone = (events & (POLLERR | POLLHUP | POLLNVAL)) != 0;

            if (!peer_gone && (events & POLLIN) != 0) {
                char buffer[4096];
                const ssize_t received = ::recv(clients[index].fd, buffer,
                                                sizeof(buffer), 0);
                if (received <= 0) {
                    peer_gone = true;
                } else {
                    clients[index].buffer.append(buffer,
                                                 static_cast<std::size_t>(received));
                    while (true) {
                        const std::size_t newline = clients[index].buffer.find('\n');
                        if (clients[index].discarding_oversized) {
                            if (newline == std::string::npos) {
                                clients[index].buffer.clear();
                                break;
                            }
                            clients[index].buffer.erase(0, newline + 1);
                            clients[index].discarding_oversized = false;
                            continue;
                        }
                        if (newline == std::string::npos) break;
                        std::string line = clients[index].buffer.substr(0, newline);
                        clients[index].buffer.erase(0, newline + 1);
                        if (!line.empty() && line.back() == '\r') line.pop_back();

                        deliver(protocol.handle_line(line, connection_id));
                        if (dead.count(connection_id) > 0) break;
                    }
                    // No newline yet but already at the cap: the finished line
                    // (content + '\n') would exceed 4096 bytes. Answer once
                    // with a malformed error, then discard until the newline.
                    if (dead.count(connection_id) == 0 &&
                        !clients[index].discarding_oversized &&
                        clients[index].buffer.size() >= 4096) {
                        deliver(protocol.handle_line(std::string(4096, ' '),
                                                     connection_id));
                        clients[index].buffer.clear();
                        clients[index].discarding_oversized = true;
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
                    ::close(client.fd);
                } else {
                    survivors.push_back(std::move(client));
                }
            }
            clients = std::move(survivors);
        }
    }

    for (const Client& client : clients) ::close(client.fd);
    ::close(server_fd);
}
