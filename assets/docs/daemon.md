# Daemon Interface

velocache runs as a standalone daemon with a local Unix domain socket. The daemon
owns the in-memory cache; clients communicate with it rather than including the
cache header or linking the cache implementation.

## Start the daemon

Build and run the server:

```bash
make v_server
./build/v_server --capacity 10
```

Capacity defaults to **3** and can be set with `--capacity` or `-c`. The daemon
loads persisted entries from `assets/cache_data.txt` at startup and listens on
`/tmp/velocache.sock`. Start the interactive client in a second terminal with
`make v_cli && ./build/v_cli`.

The current transport is a Unix domain socket; TCP is not implemented. The
socket is local to the host, so clients must run where the socket is available.

## Text protocol

Each command is one line terminated by `\n`. Commands are case-insensitive.
Keys and values are single whitespace-delimited tokens.

| Command | Result |
| --- | --- |
| `GET <key>` | Returns `VALUE <value>` on a hit or `NOT_FOUND` on a miss, including an expired entry. |
| `PUT <key> <value> [expires_at]` | Stores a value and returns `OK`. The optional expiry is an absolute Unix timestamp in seconds; omit it or use `0` for the default TTL. |
| `SAVE` | Persists the current cache and returns `OK`. |
| `CLEAR` | Clears memory and the persisted cache file; returns `OK`. |
| `DUMP` | Returns a `VALUE` response containing the persisted cache-file view. |
| `QUIT` | Returns `OK` and closes the current client session; the daemon remains running. |

Replies are newline-terminated. Invalid commands return `ERROR <reason>`.

## Connect from another process

For example, Python's standard library can connect without a Velocache-specific
client dependency:

```python
import socket

with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as client:
    client.connect("/tmp/velocache.sock")
    client.sendall(b"PUT greeting hello\n")
    print(client.recv(4096).decode(), end="")  # OK
    client.sendall(b"GET greeting\n")
    print(client.recv(4096).decode(), end="")  # VALUE hello    
```

`assets/cache_data.txt` is saved when `SAVE` is sent and during normal daemon
shutdown, including `SIGINT` and `SIGTERM`.
