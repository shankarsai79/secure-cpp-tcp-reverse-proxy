#!/usr/bin/env python3
import argparse
import socket


def run_client(host: str, port: int, message: str) -> None:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as client:
        client.connect((host, port))
        client.sendall(message.encode("utf-8"))
        response = client.recv(4096)
        print(f"Received: {response.decode('utf-8')}")


def main() -> None:
    parser = argparse.ArgumentParser(description="Simple TCP test client")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8080)
    parser.add_argument("--message", default="hello through proxy")
    args = parser.parse_args()
    run_client(args.host, args.port, args.message)


if __name__ == "__main__":
    main()
