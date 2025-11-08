#pragma once
#include "environment/simulation.hpp"
#include "environment/pipeline/channel.hpp"
#include "environment/packets/observation.hpp"
#include "environment/packets/response.hpp"
#include "environment/packets/handshake.hpp"
#include "environment/packets/reset.hpp"

class Env {
private:
    std::unique_ptr<Channel> channel;
    std::unique_ptr<Simulation> simulation;

    AgentInput inputA;
    AgentInput inputB;

public:
    Env(uint16_t port = 5555);
    ~Env();

    bool Init();
    void Close();
    void Step(bool draw=false);

    void SendObservation(const PacketTypes::Observation& obs);
    PacketTypes::Response ReceiveResponse();
};
