#pragma once
#include "environment/pipeline/channel.hpp"
#include "environment/pipeline/packet.hpp"
#include <cstring>

namespace PacketTypes {

// sent from python to env
#pragma pack(push, 1)
struct Response {
    // packet type
    static const int type = RESPONSE;

    float driveInput = 0;
    float steerInput = 0;
    int boostActive = 0; // whether it should attempt boosting
    
    static Response FromPacket(const Packet& pkt) {
        Response resp{};
        if (pkt.header.type != type) return resp;
        if (pkt.payload.size() == sizeof(Response))
            std::memcpy(&resp, pkt.payload.data(), sizeof(Response));
        return resp;
    }
};
#pragma pack(pop)

}