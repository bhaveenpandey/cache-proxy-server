#ifndef HTTP_UTILS_H
#define HTTP_UTILS_H

#include <string>

// Represents a parsed HTTP request line, e.g.:
//   GET http://example.com:80/index.html HTTP/1.1
struct ParsedRequest {
    bool valid = false;
    std::string method;   // e.g. "GET"
    std::string host;     // e.g. "example.com"
    std::string port;     // e.g. "80"
    std::string path;     // e.g. "/index.html"
    std::string rawRequest; // the full original raw request text
};

// Parses a raw HTTP proxy-style request (where the request line contains
// a full absolute URL, e.g. "GET http://host:port/path HTTP/1.1") and
// extracts method, host, port, and path.
ParsedRequest parseHttpRequest(const std::string& rawRequest);

// Builds the request that should be forwarded to the origin server.
// Converts the absolute-URL request line into an origin-style relative
// request line (e.g. "GET /path HTTP/1.1") while keeping the headers.
std::string buildOriginRequest(const ParsedRequest& req);

#endif // HTTP_UTILS_H
