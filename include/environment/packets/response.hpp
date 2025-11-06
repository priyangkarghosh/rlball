#pragma once
#include "environment/pipeline/channel.hpp"
#include "environment/pipeline/packet.hpp"
#include <cstring>

namespace PacketTypes {

// sent from python to env
struct Response {
    // packet id
    static const int id = 1;

    float driveInput;
    float steerInput;
    int boostActive; // whether it should attempt boosting
    
    static Response FromPacket(const Packet& pkt) {
        Response resp{};
        if (pkt.header.type != id) return resp;
        if (pkt.payload.size() == sizeof(Response))
            std::memcpy(&resp, pkt.payload.data(), sizeof(Response));
        return resp;
    }
};

}