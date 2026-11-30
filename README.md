# Basic ENet Chat App

A terminal chat app written in C++23. One server hosts a shared chat for multiple clients using reliable ENet messages over UDP. Everyone starts with a name such as `Guest_1` and sees when other users join, leave, or change their nickname.

## Build

There is a Makefile in the repo. The Makefile uses `clang++` by default. The only C++23 header used is `<format>`. ENet is bundled in [`enet.h`](enet.h), so you don’t need to install it separately. On Windows, the Makefile adds linker flags `ws2_32` and `winmm` automatically.

## Run

1. Start the server in one terminal.
2. Start clients in separate terminals.
3. Start chatting.

### Commands

| Command | Usage | Purpose |
| --- | --- | --- |
| `/name Alice` | Client | Set your nickname and announce the change to everyone. Use 1–16 ASCII letters, digits, or underscores. |
| `/who` | Client | Show the connected users in your client. |
| `/quit` | Client | Disconnect and exit. |
| `/quit` | Server | Disconnect all clients and shut down the server. |

## Connect from another computer

The client connects to `127.0.0.1:9999` by default, and the server listens on UDP port `9999` on all interfaces. To connect over a LAN, edit [`constants.h`](constants.h) on the client computer and set `server::host_name` to the server computer’s LAN IP address.
