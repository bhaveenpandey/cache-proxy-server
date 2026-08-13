#include "../include/ProxyServer.h"
#include "../include/HttpUtils.h"

#include <iostream>
#include <thread>
#include <cstring>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

namespace {
    const int BUFFER_SIZE = 8192;
}

ProxyServer::ProxyServer(int listenPort, size_t cacheCapacity, int cacheTtlSeconds)
    : listenPort_(listenPort), cache_(cacheCapacity, cacheTtlSeconds) {}

void ProxyServer::run() {
    int serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Failed to create socket\n";
        return;
    }

    // Allow quick restart of the server on the same port
    int opt = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(listenPort_);

    if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind to port " << listenPort_ << "\n";
        close(serverSocket);
        return;
    }

    if (listen(serverSocket, 50) < 0) {
        std::cerr << "Failed to listen\n";
        close(serverSocket);
        return;
    }

    std::cout << "Caching proxy server listening on port " << listenPort_ << "...\n";

    while (true) {
        sockaddr_in clientAddr{};
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientLen);
        if (clientSocket < 0) {
            std::cerr << "Failed to accept connection\n";
            continue;
        }

        // Handle each client on its own thread so multiple requests
        // can be served concurrently.
        std::thread(&ProxyServer::handleClient, this, clientSocket).detach();
    }

    close(serverSocket);
}

void ProxyServer::handleClient(int clientSocket) {
    char buffer[BUFFER_SIZE];
    std::string rawRequest;

    // Read the request headers (until we see the blank line "\r\n\r\n")
    while (rawRequest.find("\r\n\r\n") == std::string::npos) {
        ssize_t bytesRead = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);
        if (bytesRead <= 0) {
            close(clientSocket);
            return;
        }
        buffer[bytesRead] = '\0';
        rawRequest.append(buffer, bytesRead);
    }

    ParsedRequest parsed = parseHttpRequest(rawRequest);
    if (!parsed.valid) {
        const std::string badRequest =
            "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\n\r\n";
        send(clientSocket, badRequest.c_str(), badRequest.size(), 0);
        close(clientSocket);
        return;
    }

    // Cache key: method + full path is usually enough for a GET-only proxy
    std::string cacheKey = parsed.host + parsed.port + parsed.path;

    std::string cachedResponse;
    if (parsed.method == "GET" && cache_.get(cacheKey, cachedResponse)) {
        std::cout << "[CACHE HIT] " << parsed.host << parsed.path << "\n";
        send(clientSocket, cachedResponse.c_str(), cachedResponse.size(), 0);
        close(clientSocket);
        return;
    }

    std::cout << "[CACHE MISS] " << parsed.host << parsed.path << "\n";

    std::string originRequest = buildOriginRequest(parsed);
    std::string response = fetchFromOrigin(parsed.host, parsed.port, originRequest);

    if (!response.empty()) {
        if (parsed.method == "GET") {
            cache_.put(cacheKey, response);
        }
        send(clientSocket, response.c_str(), response.size(), 0);
    } else {
        const std::string badGateway =
            "HTTP/1.1 502 Bad Gateway\r\nContent-Length: 0\r\n\r\n";
        send(clientSocket, badGateway.c_str(), badGateway.size(), 0);
    }

    close(clientSocket);
}

std::string ProxyServer::fetchFromOrigin(const std::string& host,
                                          const std::string& port,
                                          const std::string& originRequest) {
    // Resolve host:port to an address we can connect to
    struct addrinfo hints{}, *res;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host.c_str(), port.c_str(), &hints, &res) != 0) {
        std::cerr << "Failed to resolve origin host: " << host << "\n";
        return "";
    }

    int originSocket = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (originSocket < 0) {
        freeaddrinfo(res);
        return "";
    }

    if (connect(originSocket, res->ai_addr, res->ai_addrlen) < 0) {
        std::cerr << "Failed to connect to origin: " << host << ":" << port << "\n";
        close(originSocket);
        freeaddrinfo(res);
        return "";
    }
    freeaddrinfo(res);

    // Forward the request to the origin server
    send(originSocket, originRequest.c_str(), originRequest.size(), 0);

    // Read the full response until the origin closes the connection
    std::string response;
    char buffer[BUFFER_SIZE];
    ssize_t bytesRead;
    while ((bytesRead = recv(originSocket, buffer, BUFFER_SIZE, 0)) > 0) {
        response.append(buffer, bytesRead);
    }

    close(originSocket);
    return response;
}
