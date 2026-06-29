#ifndef PROXY_SERVER_HPP
#define PROXY_SERVER_HPP

#include "config.hpp"
#include <string>

class ProxyServer {
public:
    explicit ProxyServer(const ProxyConfig& config);
    void start();

private:
    ProxyConfig config_;

    int create_listen_socket();
    int connect_to_upstream();
    void handle_client(int client_fd, const std::string& client_ip);
    bool is_client_allowed(const std::string& client_ip) const;
    void close_socket(int fd);
};

#endif
