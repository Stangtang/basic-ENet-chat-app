#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <string>
#include <string_view>

#include "../constants.h"
#include "../enet.h"

#ifdef _WIN32
#include <conio.h>
#include <windows.h>

#else
#include <poll.h>
#include <unistd.h>

#include <cerrno>

#endif

/** Send a line of text to the server.
 *
 *  @retval true on success
 *  @retval false on failure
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

#ifdef _WIN32
/** Erase count characters from end of the echoed input and move the cursor to where the erasure began.
 *
 *  @retval true on success
 *  @retval false on failure
 */
bool erase_console_input(std::size_t line_size, std::size_t count) {
    // send buffered input to console
    std::cout.flush();

    // put console buffer width and the current row and column of the cursor in screen
    const HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO screen{};
    if (!GetConsoleScreenBufferInfo(output, &screen) || screen.dwSize.X <= 0) {
        return false;
    }

    // each printable ASCII character takes up one console cell
    const std::size_t width = static_cast<std::size_t>(screen.dwSize.X);
    const std::size_t column = static_cast<std::size_t>(screen.dwCursorPosition.X);
    std::size_t end = static_cast<std::size_t>(screen.dwCursorPosition.Y) * width + column;

    // cursor can still be on the last character at the right edge
    // check the wrapping mode of console for input at least one row long
    if (column == width - 1 && line_size >= width) {
        DWORD mode = 0;
        if (!GetConsoleMode(output, &mode)) {
            return false;
        }
        if ((mode & ENABLE_WRAP_AT_EOL_OUTPUT) == 0) {  // wrapping off
            // typing past the right edge overwrites the last cell
            // clearing the whole input takes at most one row
            if (count == line_size) {
                count = width;
            }
            ++end;  // include last cell
        } else if (line_size % width == 0) {  // input fills an exact number of rows
            // the console may delay wrapping until the next character is printed
            ++end;  // include last cell as the cursor is still on it
        }
    }

    // very long input may have scrolled beyond the start of the console buffer
    // limit the erase to the cells still in the buffer
    if (count > end) {
        count = end;
    }
    const auto start = end - count;
    const COORD position{static_cast<SHORT>(start % width), static_cast<SHORT>(start / width)};

    // write spaces over the old characters
    // if every space was written, move the cursor back to the start
    DWORD erased = 0;
    return FillConsoleOutputCharacterW(output, L' ', static_cast<DWORD>(count), position, &erased) &&
           erased == count && SetConsoleCursorPosition(output, position);
}
#endif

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
        std::cout << ansi::italic << "Connection to " << server::host_name << ':' << server::port << " succeeded.\n"
                  << ansi::reset;
    } else {
        enet_peer_reset(peer);
        std::cout << ansi::italic << "Connection to " << server::host_name << ':' << server::port << " failed.\n"
                  << ansi::reset;
        std::exit(EXIT_SUCCESS);
    }

    // PROGRAM LOOP START

    std::string line;  // keep line outside loop in case message length exceeds input buffer size

#ifndef _WIN32
    // STDIN_FILENO - check standard input
    // POLLIN - tell me if there is input to read
    // 0 - start with empty result for poll() to fill in later
    pollfd input{STDIN_FILENO, POLLIN, 0};
#endif
    bool running = true;

    std::cout << ansi::bold << "\nType a message and press Enter to send.\nCommands:\n";
    std::cout << server::set_name_command << " - Set nickname\n";
    std::cout << server::get_all_users_keyword << " - List online users\n";
    std::cout << client::exit_keyword << " - Exit\n"
              << ansi::reset << std::endl;

    while (running) {
        // GET ENET EVENT
        const int service_result = enet_host_service(client, &event, client::event_idle_timeout_ms);
        if (service_result < 0) {
            std::cerr << "ENet service failed.\n";
            std::exit(EXIT_FAILURE);
        }
        if (service_result > 0) {  // Enet service succeeded
            switch (event.type) {
                case ENET_EVENT_TYPE_DISCONNECT:
                    std::cout << ansi::italic << "Server disconnected.\n"
                              << ansi::reset;
                    std::exit(EXIT_SUCCESS);
                case ENET_EVENT_TYPE_DISCONNECT_TIMEOUT:
                    std::cerr << "Connection to the server timed out.\n";
                    std::exit(EXIT_FAILURE);
                case ENET_EVENT_TYPE_RECEIVE:
                    std::string_view message(reinterpret_cast<const char*>(event.packet->data), event.packet->dataLength);
#ifdef _WIN32
                    if (!line.empty() && !erase_console_input(line.size(), line.size())) {
                        std::cout << '\n';
                    }
#endif
                    std::cout << message << std::endl;  // endl to ensure messages show up immediately
#ifdef _WIN32
                    // restore the input that was echoed before the message arrived
                    if (!line.empty()) {
                        std::cout << line << std::flush;
                    }
#endif
                    enet_packet_destroy(event.packet);
                    break;
            }
        }

        // Enet service succeded or service_result == 0 (no event occurred)

        // READ INPUT

        char buffer[client::input_buffer_size];
#ifdef _WIN32
        // read only waiting console keys so the ENet loop can keep running
        std::size_t bytes_read = 0;
        for (std::size_t i = 0; i < sizeof(buffer) && _kbhit(); ++i) {
            const int key = _getch();
            if (key == 0 || key == 0xE0) {
                // arrow keys and function keys can return a second code
                if (_kbhit()) {
                    _getch();
                }
            } else if (key == '\r' || key == '\n') {
                buffer[bytes_read++] = '\n';
            } else if (key == '\b' || (key >= ' ' && key <= '~')) {
                buffer[bytes_read++] = static_cast<char>(key);
            }
        }
#else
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
#endif

        for (std::size_t i = 0; i < static_cast<std::size_t>(bytes_read); ++i) {
#ifdef _WIN32
            // show typed characters here as _getch() reads without echoing
            if (buffer[i] == '\b') {
                if (!line.empty()) {
                    if (!erase_console_input(line.size(), 1)) {
                        std::cout << "\b \b" << std::flush;
                    }
                    line.pop_back();
                }
                continue;
            }
            std::cout << buffer[i] << std::flush;
#endif
            if (buffer[i] != '\n') {
                line += buffer[i];
                continue;
            }
            if (line == client::exit_keyword) {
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
                std::cout << ansi::italic << "Disconnection succeeded.\n"
                          << ansi::reset;
                std::exit(EXIT_SUCCESS);
        }
    }

    std::exit(EXIT_SUCCESS);
}
