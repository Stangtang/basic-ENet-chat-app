#include <cstdlib>
#include <iostream>
#include <string_view>

#include "../constants.h"
#include "../enet.h"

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

    // test message sending
    constexpr std::string_view message = "Hello from the client!";
    ENetPacket* packet = enet_packet_create(message.data(), message.size(), ENET_PACKET_FLAG_RELIABLE);
    if (!packet) {
        std::cerr << "Could not create the packet.\n";
        std::exit(EXIT_FAILURE);
    }

    // queue packet on channel 0 (the only channel)
    if (enet_peer_send(peer, 0, packet) < 0) {
        enet_packet_destroy(packet);
        std::cerr << "Could not queue the packet.\n";
        std::exit(EXIT_FAILURE);
    }

    while (enet_host_service(client, &event, client::event_idle_timeout_ms) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_RECEIVE:
                // printf("A packet of length %zu containing %s was received from %x:%hu on channel %u.\n",
                //        event.packet->dataLength,
                //        event.packet->data,
                //        event.peer->address.host,
                //        event.peer->address.port,
                //        event.channelID);

                std::string_view message(reinterpret_cast<const char*>(event.packet->data), event.packet->dataLength);
                std::cout << "Received: " << message << std::endl;

                enet_packet_destroy(event.packet);
                break;
        }
    }

    // PROGRAM LOOP END

    // pass 0 to send no data when disconnecting
    enet_peer_disconnect(peer, 0);
    while (enet_host_service(client, &event, client::disconnect_timeout_ms) > 0) {
        switch (event.type) {
            case ENET_EVENT_TYPE_RECEIVE:
                // discard any packets received while waiting for disconnection to finish
                enet_packet_destroy(event.packet);
                break;
            case ENET_EVENT_TYPE_DISCONNECT:
                std::cout << "Disconnection succeeded.\n";
                break;
        }
    }

    exit(EXIT_SUCCESS);
}