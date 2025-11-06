#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER

#include <string>
#include <vector>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>
#include "environment/pipeline/packet.hpp"

typedef SOCKET socket_t;

class Channel {
private:
    uint16_t port;
    bool server;
    socket_t socket_;

public:
    Channel(uint16_t port=5555, bool server=true);
    ~Channel();
    
    bool Open();
    bool Connect();
    void Close();
    bool SendPacket(const Packet& pkt);
    bool ReceivePacket(Packet& pkt);
};
