#pragma once
#include <cstdint>
#include <vector>

struct PacketHeader {
    uint32_t type; // type of packet
    uint32_t size; // size of packet
};

struct Packet {
    PacketHeader header;
    std::vector<uint8_t> payload; // bytes
};