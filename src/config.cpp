#include "config.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>

std::string ConfigLoader::trim(const std::string& value) {
    size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        ++start;
    }

    size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        --end;
    }

    return value.substr(start, end - start);
}

std::vector<std::string> ConfigLoader::split_csv(const std::string& value) {
    std::vector<std::string> result;
    std::stringstream ss(value);
    std::string item;

    while (std::getline(ss, item, ',')) {
        std::string trimmed = trim(item);
        if (!trimmed.empty()) {
            result.push_back(trimmed);
        }
    }
    return result;
}

ProxyConfig ConfigLoader::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Unable to open config file: " + path);
    }

    ProxyConfig config;
    std::string line;

    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        const auto separator = line.find('=');
        if (separator == std::string::npos) {
            continue;
        }

        std::string key = trim(line.substr(0, separator));
        std::string value = trim(line.substr(separator + 1));

        if (key == "listen_host") {
            config.listen_host = value;
        } else if (key == "listen_port") {
            config.listen_port = std::stoi(value);
        } else if (key == "upstream_host") {
            config.upstream_host = value;
        } else if (key == "upstream_port") {
            config.upstream_port = std::stoi(value);
        } else if (key == "connection_timeout_seconds") {
            config.connection_timeout_seconds = std::stoi(value);
        } else if (key == "allowed_client_ips") {
            config.allowed_client_ips = split_csv(value);
        }
    }

    return config;
}
