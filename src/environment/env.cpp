#include "environment/env.hpp"
#include <iostream>

Env::Env(uint16_t port) {
    channel = std::make_unique<Channel>(port, true);
    simulation = std::make_unique<Simulation>();
}

Env::~Env() { Close(); }

bool Env::Init() {
    if (!channel->Open()) {
        std::cerr << "[ERROR] Failed to open channel.\n";
        return false;
    }

    if (!channel->Connect()) {
        std::cerr << "[ERROR] Failed to connect channel.\n";
        return false;
    }
    
    std::cout << "[INFO] Channel initialized.\n";

    // init handshake
    PacketTypes::Handshake hs{};
    hs.version = 1;
    strncpy(hs.msg, "Hello Python!\0", sizeof(hs.msg));

    if (!channel->SendPacket(hs.ToPacket())) {
        std::cerr << "[ERROR] Failed to send handshake\n";
        channel->Close();
        return false;
    }
    std::cout << "[INFO] Sent handshake: " << hs.msg << "\n";

    // receive handshake
    Packet pkt;
    if (!channel->ReceivePacket(pkt)) {
        std::cerr << "[ERROR] Failed to receive handshake\n";
        channel->Close();
        return false;
    }

    auto handshake = PacketTypes::Handshake::FromPacket(pkt);
    std::cout << "[INFO] Received handshake: version=" 
            << handshake.version 
            << ", msg=" << handshake.msg << "\n";

    // wait for the initial reset
    if (channel->ReceivePacket(pkt) && pkt.header.type == RESET)
        simulation->Reset();
    return true;
}

void Env::Close() {
    if (channel) channel->Close();
}

void Env::SendObservation(const PacketTypes::Observation& obs) {
    Packet pkt = obs.ToPacket();
    if (!channel->SendPacket(pkt)) {
        std::cerr << "[ERROR] Failed to send observation.\n";
        throw std::runtime_error("Connection closed");
    }
}

PacketTypes::Response Env::ReceiveResponse() {
    Packet pkt;
    if (channel->ReceivePacket(pkt)) {
        if (pkt.header.type == RESET) {
            simulation->Reset();
            return PacketTypes::Response();
        } return PacketTypes::Response::FromPacket(pkt);
    } else {
        std::cerr << "[ERROR] Connection dropped or failed to receive response.\n";
        throw std::runtime_error("Connection closed");
    }
}

void Env::Step(bool draw) {
    simulation->Step(inputA, inputB);

    PacketTypes::Observation obsA{}, obsB{};
    simulation->GetObservations(obsA, obsB);
    
    auto query = [this](PacketTypes::Observation& obs, AgentInput& input) {
        // send observation to python
        SendObservation(obs);

        // wait and apply response
        auto response = ReceiveResponse();
        input.driveInput = response.driveInput;
        input.steerInput = response.steerInput;
        input.boostActive = response.boostActive;
    };
    
    // query with agent a, then agent b
    query(obsA, inputA);
    query(obsB, inputB);

    // draw for debugging
    if (draw) simulation->Draw();
}
