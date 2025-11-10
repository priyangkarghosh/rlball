#pragma once
#include "environment/simulation.hpp"
#include "environment/pipeline/channel.hpp"
#include "environment/packets/step.hpp"
#include "environment/packets/response.hpp"
#include "environment/packets/handshake.hpp"
#include "environment/packets/reset.hpp"
#include <iostream>

class Env {
private:
    std::unique_ptr<Channel> channel;
    std::unique_ptr<Simulation> simulation;

    AgentAction inputA;
    AgentAction inputB;

public:
    Env(uint16_t port = 5555);
    ~Env();

    bool Init();
    void Close();
    void Update(bool draw=false);
};
