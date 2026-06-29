#include "proxy_server.hpp"
#include "logger.hpp"

#include <algorithm>
#include <arpa/inet.h>
#include <cerrno>
#include <cstring>
#include <netdb.h>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

namespace {
constexpr int BACKLOG = 64;
constexpr size_t BUFFER_SIZE = 8192;
}

ProxyServer::ProxyServer(const ProxyConfig& config) : config_(config) {}

void ProxyServer::start() {
    int listen_fd = create_listen_socket();

    Logger::info("Reverse proxy listening on " + config_.listen_host + ":" + std::to_string(config_.listen_port));
    Logger::info("Forwarding traffic to upstream " + config_.upstream_host + ":" + std::to_string(config_.upstream_port));

    while (true) {
        sockaddr_in client_addr{};
        socklen_t client_len = sizeof(client_addr);

        int client_fd = accept(listen_fd, reinterpret_cast<sockaddr*>(&client_addr), &client_len);
        if (client_fd < 0) {
            Logger::error("accept failed: " + std::string(std::strerror(errno)));
            continue;
        }

        char client_ip_buffer[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip_buffer, sizeof(client_ip_buffer));
        std::string client_ip(client_ip_buffer);

        if (!is_client_allowed(client_ip)) {
            Logger::warn("Rejected client IP: " + client_ip);
            close_socket(client_fd);
            continue;
        }

        Logger::info("Accepted client: " + client_ip);
        handle_client(client_fd, client_ip);
    }
}

int ProxyServer::create_listen_socket() {
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        throw std::runtime_error("socket failed: " + std::string(std::strerror(errno)));
    }

    int reuse = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        close_socket(listen_fd);
        throw std::runtime_error("setsockopt failed: " + std::string(std::strerror(errno)));
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(static_cast<uint16_t>(config_.listen_port));

    if (inet_pton(AF_INET, config_.listen_host.c_str(), &server_addr.sin_addr) != 1) {
        close_socket(listen_fd);
        throw std::runtime_error("Invalid listen_host: " + config_.listen_host);
    }

    if (bind(listen_fd, reinterpret_cast<sockaddr*>(&server_addr), sizeof(server_addr)) < 0) {
        close_socket(listen_fd);
        throw std::runtime_error("bind failed: " + std::string(std::strerror(errno)));
    }

    if (listen(listen_fd, BACKLOG) < 0) {
        close_socket(listen_fd);
        throw std::runtime_error("listen failed: " + std::string(std::strerror(errno)));
    }

    return listen_fd;
}

int ProxyServer::connect_to_upstream() {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    addrinfo* result = nullptr;
    std::string port = std::to_string(config_.upstream_port);

    int status = getaddrinfo(config_.upstream_host.c_str(), port.c_str(), &hints, &result);
    if (status != 0) {
        throw std::runtime_error("getaddrinfo failed: " + std::string(gai_strerror(status)));
    }

    int upstream_fd = -1;
    for (addrinfo* rp = result; rp != nullptr; rp = rp->ai_next) {
        upstream_fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (upstream_fd < 0) {
            continue;
        }

        if (connect(upstream_fd, rp->ai_addr, rp->ai_addrlen) == 0) {
            break;
        }

        close_socket(upstream_fd);
        upstream_fd = -1;
    }

    freeaddrinfo(result);

    if (upstream_fd < 0) {
        throw std::runtime_error("Unable to connect to upstream");
    }

    return upstream_fd;
}

void ProxyServer::handle_client(int client_fd, const std::string& client_ip) {
    int upstream_fd = -1;

    try {
        upstream_fd = connect_to_upstream();
    } catch (const std::exception& ex) {
        Logger::error("Upstream connection failed for client " + client_ip + ": " + ex.what());
        close_socket(client_fd);
        return;
    }

    Logger::info("Connected client " + client_ip + " to upstream");

    char buffer[BUFFER_SIZE];
    bool running = true;

    while (running) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(client_fd, &read_fds);
        FD_SET(upstream_fd, &read_fds);

        int max_fd = std::max(client_fd, upstream_fd) + 1;
        timeval timeout{};
        timeout.tv_sec = config_.connection_timeout_seconds;
        timeout.tv_usec = 0;

        int ready = select(max_fd, &read_fds, nullptr, nullptr, &timeout);
        if (ready < 0) {
            Logger::error("select failed: " + std::string(std::strerror(errno)));
            break;
        }

        if (ready == 0) {
            Logger::warn("Connection timed out for client " + client_ip);
            break;
        }

        auto forward_data = [&](int from_fd, int to_fd, const std::string& direction) -> bool {
            ssize_t bytes_read = recv(from_fd, buffer, sizeof(buffer), 0);
            if (bytes_read == 0) {
                Logger::info("Connection closed by peer: " + direction);
                return false;
            }
            if (bytes_read < 0) {
                Logger::error("recv failed: " + std::string(std::strerror(errno)));
                return false;
            }

            ssize_t total_sent = 0;
            while (total_sent < bytes_read) {
                ssize_t bytes_sent = send(to_fd, buffer + total_sent, static_cast<size_t>(bytes_read - total_sent), 0);
                if (bytes_sent <= 0) {
                    Logger::error("send failed: " + std::string(std::strerror(errno)));
                    return false;
                }
                total_sent += bytes_sent;
            }

            Logger::info("Forwarded " + std::to_string(bytes_read) + " bytes: " + direction);
            return true;
        };

        if (FD_ISSET(client_fd, &read_fds)) {
            running = forward_data(client_fd, upstream_fd, "client -> upstream");
        }

        if (running && FD_ISSET(upstream_fd, &read_fds)) {
            running = forward_data(upstream_fd, client_fd, "upstream -> client");
        }
    }

    close_socket(client_fd);
    close_socket(upstream_fd);
    Logger::info("Closed client session: " + client_ip);
}

bool ProxyServer::is_client_allowed(const std::string& client_ip) const {
    if (config_.allowed_client_ips.empty()) {
        return true;
    }

    if (std::find(config_.allowed_client_ips.begin(), config_.allowed_client_ips.end(), "*") != config_.allowed_client_ips.end()) {
        return true;
    }

    return std::find(config_.allowed_client_ips.begin(), config_.allowed_client_ips.end(), client_ip) != config_.allowed_client_ips.end();
}

void ProxyServer::close_socket(int fd) {
    if (fd >= 0) {
        close(fd);
    }
}
