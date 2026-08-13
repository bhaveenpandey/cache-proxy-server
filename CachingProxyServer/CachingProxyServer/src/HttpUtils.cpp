#include "../include/HttpUtils.h"
#include <sstream>

ParsedRequest parseHttpRequest(const std::string& rawRequest) {
    ParsedRequest result;
    result.rawRequest = rawRequest;

    // The first line looks like: "GET http://host:port/path HTTP/1.1"
    std::istringstream stream(rawRequest);
    std::string requestLine;
    std::getline(stream, requestLine);

    // Strip trailing '\r' if present
    if (!requestLine.empty() && requestLine.back() == '\r') {
        requestLine.pop_back();
    }

    std::istringstream lineStream(requestLine);
    std::string urlPart, httpVersion;
    lineStream >> result.method >> urlPart >> httpVersion;

    if (result.method.empty() || urlPart.empty()) {
        result.valid = false;
        return result;
    }

    // Expecting something like: http://host:port/path
    const std::string prefix = "http://";
    std::string rest = urlPart;
    if (rest.compare(0, prefix.size(), prefix) == 0) {
        rest = rest.substr(prefix.size());
    }

    // Split off the path (everything after the first '/')
    size_t slashPos = rest.find('/');
    std::string hostPort = (slashPos == std::string::npos) ? rest : rest.substr(0, slashPos);
    result.path = (slashPos == std::string::npos) ? "/" : rest.substr(slashPos);

    // Split host and port
    size_t colonPos = hostPort.find(':');
    if (colonPos == std::string::npos) {
        result.host = hostPort;
        result.port = "80"; // default HTTP port
    } else {
        result.host = hostPort.substr(0, colonPos);
        result.port = hostPort.substr(colonPos + 1);
    }

    result.valid = !result.host.empty();
    return result;
}

std::string buildOriginRequest(const ParsedRequest& req) {
    // Take the original raw request but replace the first line with a
    // relative-path version, since origin servers expect
    // "GET /path HTTP/1.1" rather than the full absolute URL.
    std::istringstream stream(req.rawRequest);
    std::string firstLine;
    std::getline(stream, firstLine);

    std::ostringstream out;
    out << req.method << " " << req.path << " HTTP/1.1\r\n";

    // Copy the remaining headers as-is
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue; // skip blank separator line, we add our own below
        }
        out << line << "\r\n";
    }

    out << "Connection: close\r\n\r\n";
    return out.str();
}
