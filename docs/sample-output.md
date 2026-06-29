# Sample Output

## Terminal 1: Backend Echo Server

```text
Echo server listening on 127.0.0.1:9000
Accepted backend connection from 127.0.0.1:54328
```

## Terminal 2: C++ Reverse Proxy

```text
[2026-06-29 12:00:01] [INFO] Reverse proxy listening on 0.0.0.0:8080
[2026-06-29 12:00:01] [INFO] Forwarding traffic to upstream 127.0.0.1:9000
[2026-06-29 12:00:08] [INFO] Accepted client: 127.0.0.1
[2026-06-29 12:00:08] [INFO] Connected client 127.0.0.1 to upstream
[2026-06-29 12:00:08] [INFO] Forwarded 19 bytes: client -> upstream
[2026-06-29 12:00:08] [INFO] Forwarded 19 bytes: upstream -> client
[2026-06-29 12:00:08] [INFO] Connection closed by peer: client -> upstream
[2026-06-29 12:00:08] [INFO] Closed client session: 127.0.0.1
```

## Terminal 3: Client

```text
Received: hello through proxy
```
