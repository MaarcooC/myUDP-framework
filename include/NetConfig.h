#pragma once
#include <cstdint>

namespace NetConfig {
    constexpr const char* LOCALHOST = "127.0.0.1";
    constexpr uint32_t MAGIC_NUMBER = 0x53544152; // "STAR" in ASCII hex
    constexpr size_t MAX_PACKET_SIZE = 1024;

    // Port map (Node directory)
    enum Port : uint16_t {
        PORT_NODE_A = 5001, // Entity a
        PORT_NODE_B = 5002, // Entity b
    };
}