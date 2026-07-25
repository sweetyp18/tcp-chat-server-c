# TCP Multi-Client Chat Server (C)

A multi-client chat server built from scratch in C using raw TCP sockets, POSIX threads, and mutex-protected shared state — no frameworks or libraries beyond the standard C networking APIs.

---

## Features

- Multiple clients can connect and chat simultaneously
- Real-time message broadcasting — every message is relayed to all other connected clients
- Custom usernames (set on connect) instead of raw socket identifiers
- Join/leave notifications broadcast to the chat
- Thread-safe client list using a mutex, to safely handle concurrent connections
- Graceful server shutdown on Ctrl+C (SIGINT handling)

---

## Concepts Used

- **TCP sockets** — `socket()`, `bind()`, `listen()`, `accept()`, `connect()`
- **POSIX threads (pthreads)** — one thread per connected client on the server; a separate send/receive thread on the client
- **Mutex locking** — protects the shared client list from race conditions when multiple threads read/write it concurrently
- **Signal handling** — clean shutdown via `SIGINT`

---

## Project Structure

- `server.c` — the chat server: accepts connections, manages clients, broadcasts messages
- `client.c` — the chat client: connects to the server, sends/receives messages concurrently

---

## How to Run

Requires a Linux environment (or WSL on Windows) and `gcc`.

### 1. Compile
```bash
gcc server.c -o server -lpthread
gcc client.c -o client -lpthread
```

### 2. Start the server
```bash
./server
```
You should see:
```
Chat server listening on port 8080...
```

### 3. Connect clients
In separate terminal windows, run:
```bash
./client
```
Each client will be prompted for a username, then can send/receive messages in real time.

---

## Demo

![Chat Server Demo](demo.gif)
---

## Example Session

```
Terminal 1 (server):
Chat server listening on port 8080...
Sweety connected. Total clients: 1
Test2 connected. Total clients: 2
Sweety: hello everyone!

Terminal 2 (client - Sweety):
Connected to chat server as Sweety!
Test2: hi there!

Terminal 3 (client - Test2):
Connected to chat server as Test2!
Sweety: hello everyone!
```

---

## Design Notes

- The server assigns one dedicated thread per connected client, allowing it to handle multiple simultaneous conversations without blocking.
- A shared array of connected clients is protected by a mutex, since multiple threads may read or modify it at the same time (e.g., one client disconnecting while a message is being broadcast to others).
- The client uses two concurrent flows: one thread continuously listens for incoming messages from the server, while the main thread handles reading user input and sending messages — allowing simultaneous send/receive without blocking.

---

## Future Improvements

- Private messaging between specific clients
- Chat rooms/channels instead of one global broadcast
- Persistent message history (log to file or database)
- Replace threads with an event-driven model (`select()`/`epoll()`) for better scalability with many clients

---



