#include "environment/env.hpp"

Env::Env(const std::wstring& channelName) {
    channel = std::make_unique<Channel>(channelName);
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
    return true;
}

void Env::Close() { channel->Close(); }

// send observation to Python
void Env::SendObservation(const PacketTypes::Observation& obs) {
    Packet pkt = obs.ToPacket();
    if (!channel->SendPacket(pkt)) 
        std::cerr << "[ERROR] Failed to send observation.\n";
}

// receive response from Python
// -> remember this is blocking
PacketTypes::Response Env::ReceiveResponse() {
    Packet pkt;
    if (channel->ReceivePacket(pkt)) return PacketTypes::Response::FromPacket(pkt);
    std::cerr << "[ERROR] Failed to receive response, returning default.\n";
    return PacketTypes::Response{};
}

void Env::Step() {
    simulation->Step(inputA, inputB);

    PacketTypes::Observation obsA{}, obsB{};
    simulation->GetObservations(obsA, obsB);

    // sends observation and receives response
    auto sendAndApply = [this](PacketTypes::Observation& obs, AgentInput& input) {
        SendObservation(obs);
        auto response = ReceiveResponse();
        input.driveInput = response.driveInput;
        input.steerInput = response.steerInput;
        input.boostActive = response.boostActive;
    };

    sendAndApply(obsA, inputA);
    sendAndApply(obsB, inputB);
}