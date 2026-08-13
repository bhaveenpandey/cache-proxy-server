#include "../include/ProxyServer.h"
#include <iostream>
#include <cstdlib>

// Usage:
//   ./proxy_server [port] [cache_capacity] [ttl_seconds]
//
// Defaults: port=8080, cache_capacity=100 entries, ttl=60 seconds
int main(int argc, char* argv[]) {
    int port = 8080;
    size_t cacheCapacity = 100;
    int ttlSeconds = 60;

    if (argc >= 2) port = std::atoi(argv[1]);
    if (argc >= 3) cacheCapacity = static_cast<size_t>(std::atoi(argv[2]));
    if (argc >= 4) ttlSeconds = std::atoi(argv[3]);

    std::cout << "Starting caching proxy server\n";
    std::cout << "  Port:            " << port << "\n";
    std::cout << "  Cache capacity:  " << cacheCapacity << " entries\n";
    std::cout << "  TTL:             " << ttlSeconds << " seconds\n";

    ProxyServer server(port, cacheCapacity, ttlSeconds);
    server.run();

    return 0;
}
