#include "environment/env.hpp"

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
    Packets::Handshake hs{};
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

    auto handshake = Packets::Handshake::FromPacket(pkt);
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

void Env::Update(bool draw) {
    auto step = simulation->Step(inputA, inputB);
    if (!step.has_value()) return;

    Packets::Step& stepPkt = *step;
    if (!channel->SendPacket(stepPkt.ToPacket())) {
        std::cerr << "[ERROR] Failed to send observation.\n";
        throw std::runtime_error("Connection closed");
    }

    Packet pkt;
    if (channel->ReceivePacket(pkt)) {
        if (pkt.header.type == RESET) simulation->Reset();
        else if (pkt.header.type == RESPONSE) {
            auto resp = Packets::Response::FromPacket(pkt);
            inputA = resp.actions[0];
            inputB = resp.actions[1];
        }
    } else {
        std::cerr << "[ERROR] Connection dropped or failed to receive response.\n";
        throw std::runtime_error("Connection closed");
    }

    // draw for debugging
    if (draw) simulation->Draw();
}
