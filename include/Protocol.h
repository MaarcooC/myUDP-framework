#pragma once
#include <cstdint>
#include "NetConfig.h"

// packet type, can be used to send multiple types of data
enum class PacketType : uint8_t {
    TYPE1 = 1,
    TYPE2   = 2
};

enum class SenderId : uint8_t {
    NODE_A = 1,
    NODE_B = 2
};

// Force 1-byte alignment to prevent compiler padding
#pragma pack(push, 1)

// packet header
struct PacketHeader {
    uint32_t magic_number;
    PacketType type;
    SenderId sender;
    uint32_t sequence_number; // packet number to prevent udp problems
    double timestamp;
};

// type 1 packet
struct Type1Packet {
    PacketHeader header;
    int x;
    int y;
};

// type 2 packet
struct Type2Packet {
    PacketHeader header;
    double x;
    double y;
};

#pragma pack(pop)