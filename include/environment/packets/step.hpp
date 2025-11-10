#pragma once
#include <cstdint>
#include <vector>
#include <cstring>
#include "environment/pipeline/channel.hpp"
#include "environment/pipeline/packet.hpp"
#include "environment/agent.hpp"

namespace Packets {

struct Step {
    static constexpr int type = STEP;
    
    int numAgents;
    std::vector<AgentObservation> observations;
    std::vector<float> rewards;

    // global state
    int terminated;
    int truncated;
    
    Packet ToPacket() const {
        Packet pkt{};
        pkt.header.type = type;
        
        // calculate payload size
        const size_t obsSize = observations.size() * sizeof(AgentObservation);
        const size_t rewardSize = rewards.size() * sizeof(float);
        pkt.header.size = sizeof(numAgents) + sizeof(terminated) + sizeof(truncated) + obsSize + rewardSize;
        
        // allocate memory and serialize
        pkt.payload.resize(pkt.header.size);
        uint8_t* ptr = pkt.payload.data();
        
        std::memcpy(ptr, &numAgents, sizeof(numAgents));
        ptr += sizeof(numAgents);
        
        std::memcpy(ptr, &terminated, sizeof(terminated));
        ptr += sizeof(terminated);
        
        std::memcpy(ptr, &truncated, sizeof(truncated));
        ptr += sizeof(truncated);
        
        std::memcpy(ptr, observations.data(), obsSize);
        ptr += obsSize;
        
        std::memcpy(ptr, rewards.data(), rewardSize);
        return pkt;
    }
};

} // namespace PacketTypes