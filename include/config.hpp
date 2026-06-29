#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <string>
#include <vector>

struct ProxyConfig {
    std::string listen_host = "0.0.0.0";
    int listen_port = 8080;
    std::string upstream_host = "127.0.0.1";
    int upstream_port = 9000;
    int connection_timeout_seconds = 30;
    std::vector<std::string> allowed_client_ips;
};

class ConfigLoader {
public:
    static ProxyConfig load(const std::string& path);

private:
    static std::string trim(const std::string& value);
    static std::vector<std::string> split_csv(const std::string& value);
};

#endif
