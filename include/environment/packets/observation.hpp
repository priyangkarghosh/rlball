#pragma once
#include <cstdint>
#include <vector>
#include <cstring>
#include "environment/pipeline/channel.hpp"
#include "environment/pipeline/packet.hpp"

namespace PacketTypes {

// sent from env to training loop
#pragma pack(push, 1)
struct Observation {
    static const int type = OBSERVATION;

    // ============
    // SELF
    // ============
    int SELF_side;
    float SELF_posX; 
    float SELF_posY;
    float SELF_velX; 
    float SELF_velY; 
    float SELF_ang; 
    float SELF_angVel;
    float SELF_boostRatio;
    float SELF_driveInput;
    float SELF_steerInput;
    int SELF_isBoosting;

    // ============
    // OPPOSITION
    // ============
    float OPP_posX; 
    float OPP_posY;
    float OPP_velX; 
    float OPP_velY; 
    float OPP_ang; 
    float OPP_angVel;

    // ============
    // BALL
    // ============
    float BALL_posX;
    float BALL_posY;
    float BALL_velX;
    float BALL_velY;

    // ============
    // RL
    // ============
    float reward;
    int terminated;
    int truncated;

    Packet ToPacket() const {
        Packet pkt{};
        pkt.header.type = type;
        pkt.header.size = sizeof(Observation);
        pkt.payload.resize(pkt.header.size);
        std::memcpy(pkt.payload.data(), this, sizeof(Observation));
        return pkt;
    }
};
#pragma pack(pop)

}