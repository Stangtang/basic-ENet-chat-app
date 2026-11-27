#include <cerrno>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

#include "../constants.h"
#include "../enet.h"
#include "poll.h"

/*
Send a line of text to the server.
Return true on success, false otherwise.
*/
bool send_line(ENetPeer* peer, std::string_view line) {
    ENetPacket* packet = enet_packet_create(line.data(), line.size(), ENET_PACKET_FLAG_RELIABLE);
    if (!packet) {
        return false;
    }

    if (enet_peer_send(peer, 0, packet) == 0) {  // success
        return true;
    }

    enet_packet_destroy(packet);
    return false;
}

int main() {
    if (enet_initialize()) {
        std::cerr << "An error occurred while initializing ENet.\n";
        std::exit(EXIT_FAILURE);
    }
    std::atexit(&enet_deinitialize);

    // pass NULL address to create client host and not server host
    // static storage lets the atexit lambda access client w/o taking it as an argument
    static ENetHost* client = enet_host_create(NULL, client::outgoing_connections, client::channels, client::incoming_bandwidth, client::outgoing_bandwidth);
    if (!client) {
        std::cerr << "An error occurred while trying to create an ENet client host.\n";
        std::exit(EXIT_FAILURE);
    }
    std::atexit([] { enet_host_destroy(client); });

    ENetAddress address{};
    address.port = server::port;
    if (enet_address_set_host(&address, server::host_name)) {
        std::cerr << "Failed to resolve server hostname '" << server::host_name << "'.\n";
        std::exit(EXIT_FAILURE);
    }

    // the server is the peer
    // pass 0 to not send data data upon connection
    ENetPeer* peer = enet_host_connect(client, &address, client::channels, 0);
    if (!peer) {
        std::cerr << "No available peers for initiating an ENet connection.\n";
        std::exit(EXIT_FAILURE);
    }

    // check if server has responded
    ENetEvent event;
    if (enet_host_service(client, &event, client::connect_timeout_ms) > 0 && event.type == ENET_EVENT_TYPE_CONNECT) {
        std::cout << "Connection to " << server::host_name << ':' << server::port << " succeeded.\n";
    } else {
        enet_peer_reset(peer);
        std::cout << "Connection to " << server::host_name << ':' << server::port << " failed.\n";
        std::exit(EXIT_SUCCESS);
    }

    // PROGRAM LOOP START

    std::string line;  // keep line outside loop in case message length exceeds input buffer size

    // STDIN_FILENO - check standard input
    // POLLIN - tell me if there is input to read
    // 0 - start with empty result for poll() to fill in later
    pollfd input{STDIN_FILENO, POLLIN, 0};
    bool running = true;

    std::cout << "Type a message and press Enter. Input /quit to exit." << std::endl;

    while (running) {
        // GET ENET EVENT
        const int service_result = enet_host_service(client, &event, client::event_idle_timeout_ms);
        if (service_result < 0) {
            std::cerr << "ENet service failed.\n";
            std::exit(EXIT_FAILURE);
        }
        if (service_result > 0) {  // Enet service succeeded
            switch (event.type) {
                case ENET_EVENT_TYPE_RECEIVE: {  // braces to give message its own scope
                    std::string_view message(reinterpret_cast<const char*>(event.packet->data), event.packet->dataLength);
                    std::cout << "Received: " << message << std::endl;  // endl to ensure messages show up immediately
                    enet_packet_destroy(event.packet);
                    break;
                }
                case ENET_EVENT_TYPE_DISCONNECT:
                    std::cout << "Server disconnected.\n";
                    std::exit(EXIT_SUCCESS);
                case ENET_EVENT_TYPE_DISCONNECT_TIMEOUT:
                    std::cerr << "Connection to the server timed out.\n";
                    std::exit(EXIT_FAILURE);
            }
        }

        // Enet service succeded or service_result == 0 (no event occurred)

        // READ INPUT

        // 1 - check one input source
        // 0 - wait zero milliseconds
        const int can_read = poll(&input, 1, 0);
        if (can_read == 0 || (can_read < 0 && errno == EINTR)) {  // EINTR is error code for interrupted system call
            continue;
        }
        if (can_read < 0) {
            std::cerr << "Could not check terminal input.\n";
            std::exit(EXIT_FAILURE);
        }

        // program can read from terminal

        char buffer[client::input_buffer_size];
        // ssize_t is size_t that can also be -1
        const ssize_t bytes_read = read(STDIN_FILENO, buffer, sizeof(buffer));
        if (bytes_read < 0) {
            if (errno == EINTR) {
                continue;
            }

            // another error other than interrupted system call
            std::cerr << "Could not read terminal input.\n";
            std::exit(EXIT_FAILURE);
        }
        if (bytes_read == 0) {
            break;
        }

        for (ssize_t i = 0; i < bytes_read; ++i) {
            if (buffer[i] != '\n') {
                line += buffer[i];
                continue;
            }
            if (line == "/quit") {
                running = false;
                break;
            }
            if (!line.empty() && !send_line(peer, line)) {
                std::cerr << "Could not queue the message.\n";
                std::exit(EXIT_FAILURE);
            }
            // send_line() succeeded
            line.clear();
        }
    }

    // PROGRAM LOOP END

    // disconnect later to let queued messages send
    // pass 0 to send no data when disconnecting
    enet_peer_disconnect_later(peer, 0);
    while (enet_host_service(client, &event, client::disconnect_timeout_ms) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_RECEIVE:
                // discard any packets received while waiting for disconnection to finish
                enet_packet_destroy(event.packet);
                break;
            case ENET_EVENT_TYPE_DISCONNECT:
                std::cout << "Disconnection succeeded.\n";
                std::exit(EXIT_SUCCESS);
        }
    }

    std::exit(EXIT_SUCCESS);
}