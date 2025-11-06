#pragma once
#include "environment/simulation.hpp"
#include "environment/pipeline/channel.hpp"
#include "environment/packets/observation.hpp"
#include "environment/packets/response.hpp"

class Env {
private:
    std::unique_ptr<Channel> channel;
    std::unique_ptr<Simulation> simulation;

    AgentInput inputA;
    AgentInput inputB;

public:
    Env(const std::wstring& channelName);
    ~Env();

    bool Init();
    void Close();
    void Step();

    void SendObservation(const PacketTypes::Observation& obs);
    PacketTypes::Response ReceiveResponse();
};
