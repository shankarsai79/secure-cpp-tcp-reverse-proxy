#!/usr/bin/env python3
import argparse
import socket


def run_server(host: str, port: int) -> None:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind((host, port))
        server.listen(10)
        print(f"Echo server listening on {host}:{port}")

        while True:
            conn, addr = server.accept()
            with conn:
                print(f"Accepted backend connection from {addr[0]}:{addr[1]}")
                while True:
                    data = conn.recv(4096)
                    if not data:
                        break
                    conn.sendall(data)


def main() -> None:
    parser = argparse.ArgumentParser(description="Simple TCP echo backend server")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=9000)
    args = parser.parse_args()
    run_server(args.host, args.port)


if __name__ == "__main__":
    main()
