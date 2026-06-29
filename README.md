# Secure C++ TCP Reverse Proxy

A lightweight Linux-based TCP reverse proxy built in C++ to demonstrate backend networking, socket programming, TCP/IP, reverse proxy design, secure coding, and production-style observability.

This project is designed for backend/system software engineering portfolios and is inspired by real-world enterprise gateway and VPN-style traffic forwarding concepts. It does not contain any proprietary or company-specific implementation.

## Key Features

- Multi-client TCP reverse proxy using C++ and Linux sockets
- Forwards client traffic to a configurable upstream backend server
- Uses `select()`-based I/O multiplexing
- Connection timeout handling
- Basic IP allowlist support
- Configurable listen host, listen port, upstream host, and upstream port
- Safe buffer handling using fixed-size buffers and explicit byte counts
- Structured logging for connection lifecycle and errors
- Includes a Python echo server and client for local testing

## Skills Demonstrated

C++, Linux, TCP/IP, Socket Programming, Reverse Proxy, Backend Systems, Network Security, Secure Coding, Root Cause Analysis, Production Debugging, Python Automation.

## Architecture

```text
+-------------+        +----------------------+        +----------------+
| TCP Client  | <----> | C++ Reverse Proxy    | <----> | Backend Server |
+-------------+        +----------------------+        +----------------+
                         - Accepts clients
                         - Validates source IP
                         - Connects upstream
                         - Forwards traffic both ways
                         - Logs events and errors
```

## Project Structure

```text
secure-cpp-tcp-reverse-proxy/
├── include/
│   ├── config.hpp
│   ├── logger.hpp
│   └── proxy_server.hpp
├── src/
│   ├── config.cpp
│   ├── logger.cpp
│   ├── main.cpp
│   └── proxy_server.cpp
├── config/
│   └── proxy.conf
├── scripts/
│   ├── echo_client.py
│   └── echo_server.py
├── docs/
│   └── sample-output.md
├── Makefile
├── .gitignore
└── README.md
```

## Build

```bash
make
```

## Run

Terminal 1: start test backend server.

```bash
python3 scripts/echo_server.py --host 127.0.0.1 --port 9000
```

Terminal 2: start reverse proxy.

```bash
./build/tcp_reverse_proxy config/proxy.conf
```

Terminal 3: send test traffic through proxy.

```bash
python3 scripts/echo_client.py --host 127.0.0.1 --port 8080 --message "hello through proxy"
```

Expected response:

```text
Received: hello through proxy
```

## Example Configuration

```ini
listen_host=0.0.0.0
listen_port=8080
upstream_host=127.0.0.1
upstream_port=9000
connection_timeout_seconds=30
allowed_client_ips=127.0.0.1
```

Use `allowed_client_ips=*` to allow all clients.

## Clean Build

```bash
make clean
make
```

## Resume-Friendly Project Description

Built a secure C++ TCP reverse proxy on Linux using socket programming and TCP/IP concepts. Implemented configurable upstream routing, IP allowlisting, timeout handling, safe buffer management, structured logging, and Python-based test automation to validate end-to-end client-server traffic forwarding.

## Disclaimer

This is a learning and portfolio project. It does not implement production-grade TLS termination, authentication, load balancing, or advanced security controls.
