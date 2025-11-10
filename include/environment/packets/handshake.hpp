#pragma once
#include <cstdint>
#include <vector>
#include <cstring>
#include "environment/pipeline/packet.hpp"

namespace Packets {

#pragma pack(push, 1)
struct Handshake {
    static constexpr int type = HANDSHAKE;

    uint32_t version;
    char msg[32];
    
    Packet ToPacket() const {
        Packet pkt{};
        pkt.header.type = type;
        pkt.header.size = sizeof(Handshake);
        pkt.payload.resize(pkt.header.size);
        std::memcpy(pkt.payload.data(), this, sizeof(Handshake));
        return pkt;
    }

    static Handshake FromPacket(const Packet& pkt) {
        Handshake hs{};
        if (pkt.header.type != type) return hs;
        if (pkt.header.size != sizeof(Handshake)) return hs;
        std::memcpy(&hs, pkt.payload.data(), sizeof(Handshake));
        return hs;
    }
};
#pragma pack(pop)

}
