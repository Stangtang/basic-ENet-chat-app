# Basic ENet Chat App

A terminal chat app written in C++23. Multiple clients join a shared chat hosted by a single server. The app uses ENet to send reliable messages over UDP. Each user starts with a nickname such as `Guest_1`, and everyone in the chat sees when someone joins, leaves, or changes their nickname.

## Build

Run `make` from the repository root. The Makefile uses `clang++` by default. Your C++ standard library needs to support `<format>`.

ENet is bundled in [`enet.h`](enet.h). On Windows, the Makefile automatically links `ws2_32` and `winmm`.

## Run

1. Start the server in one terminal.
2. Start each client in its own terminal.
3. Type a message in a client to send it to the shared chat.

### Commands

| Command | Run in | What it does |
| --- | --- | --- |
| `/name [new_nickname]` | Client | Change your nickname and announce it to the chat. |
| `/who` | Client | List connected users. |
| `/quit` | Client | Disconnect and exit. |
| `/quit` | Server | Disconnect all clients and shut down the server. |

## Connect from another computer

By default, the client connects to `127.0.0.1:9999`. To connect over a LAN, set `server::host_name` in [`constants.h`](constants.h) to the server computer’s LAN IP address.
