#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <format>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>

#include "../constants.h"
#include "../enet.h"

void send_outgoing_text(ENetHost* server, ENetPeer* peer, bool private_reply, std::string_view text) {
    ENetPacket* packet = enet_packet_create(text.data(), text.size(), ENET_PACKET_FLAG_RELIABLE);
    if (!packet) {
        return;
    }

    if (!private_reply) {
        enet_host_broadcast(server, 0, packet);
    } else if (enet_peer_send(peer, 0, packet) < 0) {  // failure
        enet_packet_destroy(packet);
    }
}

int main() {
    if (enet_initialize()) {
        std::cerr << "An error occurred while initializing ENet.\n";
        std::exit(EXIT_FAILURE);
    }
    std::atexit(&enet_deinitialize);

    ENetAddress address{};
    address.host = ENET_HOST_ANY;
    address.port = server::port;

    // static storage lets the atexit lambda access server w/o taking it as an argument
    static ENetHost* server = enet_host_create(&address, server::max_peers, server::channels, server::incoming_bandwidth, server::outgoing_bandwidth);
    if (!server) {
        std::cerr << "An error occurred while trying to create an ENet server host.\n";
        std::exit(EXIT_FAILURE);
    }
    std::atexit([] { enet_host_destroy(server); });

    std::unordered_map<ENetPeer*, std::string> names;

    const auto get_display_name = [&names](ENetPeer* peer) {
        const auto saved_name = names.find(peer);
        if (saved_name != names.end()) {
            return saved_name->second;
        }
        return "Guest_" + std::to_string(peer->incomingPeerID + 1);
    };

    std::cout << ansi::bold << "Type " << server::exit_keyword << " and press Enter to shut down the server.\n"
              << std::endl
              << ansi::reset;

    std::atomic<bool> quit_requested = false;
    std::thread console_input([&quit_requested] {
        for (std::string command; std::getline(std::cin, command);) {
            if (!command.empty() && command.back() == '\r') {  // handle windows line endings
                command.pop_back();
            }
            if (command == server::exit_keyword) {
                quit_requested = true;
                return;
            }
        }
    });

    // PROGRAM LOOP START

    std::string outgoing_text;

    ENetEvent event;
    while (!quit_requested) {
        if (enet_host_service(server, &event, server::event_idle_timeout_ms) <= 0) {  // Enet service failed or nothing happened
            continue;
        }

        // Enet service succeeded

        ENetPeer* peer = event.peer;
        const std::string display_name = get_display_name(peer);

        outgoing_text.clear();

        switch (event.type) {
            case ENET_EVENT_TYPE_CONNECT:
                // printf("A client connected from %x:%hu.\n",
                //        event.peer->address.host,
                //        event.peer->address.port);

                outgoing_text = ansi::italic;
                outgoing_text.append(display_name).append(" connected.").append(ansi::reset);
                send_outgoing_text(server, peer, false, outgoing_text);

                std::cout << outgoing_text << '\n';
                break;
            case ENET_EVENT_TYPE_DISCONNECT_TIMEOUT:
                [[fallthrough]];
            case ENET_EVENT_TYPE_DISCONNECT:
                // printf("%x:%hu disconnected.\n",
                //        event.peer->address.host,
                //        event.peer->address.port);

                outgoing_text = ansi::italic;
                outgoing_text.append(display_name).append(" disconnected.").append(ansi::reset);
                send_outgoing_text(server, peer, false, outgoing_text);

                names.erase(event.peer);

                std::cout << outgoing_text << '\n';
                break;
            case ENET_EVENT_TYPE_RECEIVE:
                bool private_reply = false;

                std::string_view message(reinterpret_cast<const char*>(event.packet->data), event.packet->dataLength);
                const auto separator = message.find(' ');

                if (message == server::get_all_users_keyword) {
                    private_reply = true;

                    outgoing_text = ansi::italic;
                    outgoing_text += "Online:";
                    std::string_view separator = " ";

                    for (std::size_t i = 0; i < server->peerCount; ++i) {
                        ENetPeer* connected_peer = &server->peers[i];
                        if (enet_peer_get_state(connected_peer) == ENET_PEER_STATE_CONNECTED) {
                            outgoing_text.append(separator);
                            outgoing_text += get_display_name(connected_peer);
                            separator = ", ";
                        }
                    }
                    outgoing_text += ansi::reset;
                } else if (message.substr(0, separator) == server::set_name_command) {  // sender would like to set a new name
                    outgoing_text = ansi::italic;
                    const auto requested = separator == std::string_view::npos
                                               ? std::string_view{}
                                               : message.substr(separator + 1);

                    const bool valid = !requested.empty() && requested.size() <= server::max_name_length &&
                                       requested.find_first_not_of(server::allowed_name_chars) == std::string_view::npos;

                    if (!valid) {
                        outgoing_text += std::format("Use {} with 1-{} letters, digits, or underscores.",
                                                     server::set_name_command, server::max_name_length);
                        private_reply = true;
                    } else if (std::any_of(names.begin(), names.end(), [peer, requested](const auto& entry) {
                                   return entry.first != peer && entry.second == requested;
                               })) {
                        outgoing_text += "That name is already in use.";
                        private_reply = true;
                    } else {
                        names.insert_or_assign(peer, std::string(requested));
                        outgoing_text += display_name + " is now ";
                        outgoing_text += requested;
                        outgoing_text += '.';
                    }
                    outgoing_text += ansi::reset;
                } else {
                    outgoing_text = display_name + ": ";
                    outgoing_text.append(message);
                }

                send_outgoing_text(server, peer, private_reply, outgoing_text);

                enet_packet_destroy(event.packet);

                std::cout << outgoing_text << '\n';
                break;
        }
    }

    // PROGRAM LOOP END

    console_input.join();  // wait for console checking thread to finish

    std::cout << ansi::bold << "\nShutting down server.\n"
              << ansi::reset;

    for (std::size_t i = 0; i < server->peerCount; ++i) {
        ENetPeer* peer = &server->peers[i];
        if (enet_peer_get_state(peer) == ENET_PEER_STATE_CONNECTED) {
            enet_peer_disconnect_now(peer, 0);
        }
    }

    exit(EXIT_SUCCESS);
}