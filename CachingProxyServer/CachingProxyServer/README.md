# Caching Proxy Server (C++)

A lightweight HTTP forward proxy server written in C++ using raw POSIX
sockets. It sits between a client and an origin server, forwards requests,
and **caches responses in memory** to reduce latency and origin load on
repeated requests.

## How it works

```
Client  --request-->  Proxy Server  --request-->  Origin Server
Client  <--response--  Proxy Server  <--response--  Origin Server
                              |
                        ┌─────▼─────┐
                        │ LRU Cache │  (in-memory, TTL-based)
                        └───────────┘
```

1. The proxy listens on a TCP port and accepts client connections.
2. Each client is handled on its own thread (basic concurrency).
3. The raw HTTP request is parsed. Requests must be in **proxy style**,
   i.e. the request line contains the full absolute URL:
   `GET http://host:port/path HTTP/1.1`
4. The proxy checks its **LRU (Least Recently Used) cache**, keyed by the
   requested URL:
   - **Cache HIT (and fresh)** → the cached response is returned
     immediately, no origin contact needed.
   - **Cache MISS (or expired)** → the proxy opens a new connection to
     the origin server, forwards the request, reads the response, stores
     it in the cache, and returns it to the client.
5. Cache entries expire based on a configurable **TTL (time-to-live)**.
   When the cache is full, the **least recently used** entry is evicted
   to make room for new entries.

## Project structure

```
CachingProxyServer/
├── include/
│   ├── LRUCache.h      # Thread-safe LRU cache with TTL expiration
│   ├── HttpUtils.h      # HTTP request parsing utilities
│   └── ProxyServer.h    # Main proxy server class
├── src/
│   ├── main.cpp          # Entry point
│   ├── ProxyServer.cpp   # Socket handling, request routing, forwarding
│   └── HttpUtils.cpp     # HTTP request line parsing implementation
├── Makefile
└── README.md
```

## Key components

- **`LRUCache`** — a hashmap (`std::unordered_map`) combined with a
  doubly linked list (`std::list`) to give O(1) average-case `get`/`put`
  with least-recently-used eviction, plus TTL-based freshness checks.
  Thread-safe via a mutex.
- **`HttpUtils`** — parses the raw HTTP request line to extract the
  method, host, port, and path, and rebuilds a proper origin-style
  request (relative path instead of absolute URL) to forward upstream.
- **`ProxyServer`** — owns the listening socket, accepts connections,
  spawns a thread per client, and coordinates cache lookups with
  origin-server forwarding.

## Building

Requires a C++17 compiler and a POSIX system (Linux/macOS).

```bash
make
```

This produces a `proxy_server` executable.

## Running

```bash
./proxy_server [port] [cache_capacity] [ttl_seconds]

# Example: listen on port 8080, cache up to 100 entries, 60s TTL
./proxy_server 8080 100 60
```

## Testing it locally

Start any simple HTTP server to act as the "origin" (e.g. Python's
built-in server):

```bash
python3 -m http.server 9000
```

Then send a proxy-style request (note the absolute URL in the request
line) using `curl` with the `-x` (proxy) flag, or raw `nc`:

```bash
curl -x http://127.0.0.1:8080 http://127.0.0.1:9000/index.html
```

Run the same request twice — the first will be a **cache miss** (fetched
from the origin), the second will be a **cache hit** (served instantly
from memory). The server logs `[CACHE HIT]` / `[CACHE MISS]` to stdout
for each request.

## Possible extensions

- Support `Cache-Control` / `Expires` HTTP headers instead of a fixed TTL
- Add HTTPS/TLS support (CONNECT tunneling)
- Replace the in-process cache with a shared distributed cache (e.g.
  Redis) so multiple proxy instances share the same cache
- Add configurable eviction policies (LFU as an alternative to LRU)
- Add request/response size limits and better error handling for
  malformed requests

## License

MIT
