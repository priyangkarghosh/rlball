#pragma once
#include "environment/pipeline/channel.hpp"
#include "environment/pipeline/packet.hpp"
#include "environment/agent.hpp"
#include <cstring>

namespace Packets {

// sent from python to env
struct Response {
    // packet type
    static constexpr int type = RESPONSE;

    //
    int numAgents;
    std::vector<AgentAction> actions;
    
    static Response FromPacket(const Packet& pkt) {
        Response resp{};
        if (pkt.header.type != type) return resp;
        if (pkt.payload.size() < sizeof(int)) return resp;
        
        const uint8_t* ptr = pkt.payload.data();
        std::memcpy(&resp.numAgents, ptr, sizeof(resp.numAgents));
        ptr += sizeof(resp.numAgents);
        
        const size_t actionsSize = resp.numAgents * sizeof(AgentAction);
        if (pkt.payload.size() != sizeof(int) + actionsSize) return resp;
        
        resp.actions.resize(resp.numAgents);
        std::memcpy(resp.actions.data(), ptr, actionsSize);
        return resp;
    }
};

}