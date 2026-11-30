#pragma once

#include <cstddef>
#include <string_view>

#include "enet.h"

namespace server {
inline constexpr const char* host_name = "127.0.0.1";  // localhost
inline constexpr enet_uint16 port = 9999;
inline constexpr std::size_t max_peers = 32;
inline constexpr std::size_t channels = 1;
inline constexpr enet_uint32 incoming_bandwidth = 0, outgoing_bandwidth = 0;  // do not limit bandwidth
inline constexpr enet_uint32 event_idle_timeout_ms = 100;
inline constexpr std::string_view get_all_users_keyword = "/who";
inline constexpr std::string_view set_name_command = "/name";
inline constexpr std::size_t max_name_length = 16;
inline constexpr std::string_view allowed_name_chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_";
inline constexpr std::string_view exit_keyword = "/quit";
}  // namespace server

namespace client {
inline constexpr std::size_t outgoing_connections = 1;
inline constexpr std::size_t channels = 1;
inline constexpr enet_uint32 incoming_bandwidth = 0, outgoing_bandwidth = 0;  // do not limit bandwidth
inline constexpr enet_uint32 connect_timeout_ms = 5000, disconnect_timeout_ms = 3000, event_idle_timeout_ms = 25;
inline constexpr std::size_t input_buffer_size = 512;
inline constexpr std::string_view exit_keyword = "/quit";
}  // namespace client

namespace ansi {
inline constexpr std::string_view italic = "\u001b[3m";
inline constexpr std::string_view bold = "\033[1m";
inline constexpr std::string_view reset = "\033[0m";
}  // namespace ansi