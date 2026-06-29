# Multi-Client Chat Server in C

## Features
- Multiple clients can connect to the server and chat
- Each client runs in its own thread on the server
- Messages are broadcast to all connected clients
- Type `exit` to leave the chat

## Technologies
- C
- POSIX Threads (pthread)
- TCP Sockets (AF_INET)
- Linux terminal (GCC/Clang)

## How to Run

### 1. Compile
```sh
make
```

### 2. Start the server
```sh
./server
```

### 3. Start one or more clients (separate terminals)
```sh
./client
```

### 4. Chat!
- Enter your name when prompted
- Type messages and see them broadcast to all clients
- Type `exit` to leave

## Notes
- Default server IP is `127.0.0.1` (localhost) and port is `8080`. You can change these in the source if needed.
- Server supports up to 100 clients by default (see `MAX_CLIENTS` in `server.c`).

## Example Output

**Terminal 1 (server):**
```
=== WELCOME TO THE CHATROOM ===
Alice has joined
Bob has joined
Alice: Hello everyone!
Bob: Hi Alice!
Bob has left
```

**Terminal 2 (client):**
```
Please enter your name: Alice
=== WELCOME TO THE CHAT ===
> Hello everyone!
> exit
Bye
```