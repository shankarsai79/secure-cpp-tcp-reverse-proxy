#include "config.hpp"
#include "logger.hpp"
#include "proxy_server.hpp"

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <config-file>" << std::endl;
        return 1;
    }

    try {
        ProxyConfig config = ConfigLoader::load(argv[1]);
        ProxyServer server(config);
        server.start();
    } catch (const std::exception& ex) {
        Logger::error(ex.what());
        return 1;
    }

    return 0;
}
