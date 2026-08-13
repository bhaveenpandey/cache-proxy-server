#ifndef PROXY_SERVER_H
#define PROXY_SERVER_H

#include <string>
#include "LRUCache.h"

// ProxyServer: a simple caching HTTP forward proxy.
//
// High-level flow for every request:
//   1. Accept a client connection.
//   2. Parse the raw HTTP request (expects proxy-style absolute URLs).
//   3. Check the LRU cache for a fresh cached response.
//        - HIT  -> serve the cached response immediately.
//        - MISS -> open a new socket to the origin server, forward the
//                  request, read the response, cache it, then serve it.
//   4. Send the response back to the client and close the connection.
class ProxyServer {
public:
    ProxyServer(int listenPort, size_t cacheCapacity, int cacheTtlSeconds);

    // Starts listening and serving requests. Blocks forever (or until
    // the process is killed).
    void run();

private:
    int listenPort_;
    LRUCache cache_;

    void handleClient(int clientSocket);
    std::string fetchFromOrigin(const std::string& host,
                                 const std::string& port,
                                 const std::string& originRequest);
};

#endif // PROXY_SERVER_H
