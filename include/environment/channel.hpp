#pragma once
#include <windows.h>
#include <string>
#include <iostream>
#include "environment/packet.hpp"

class Channel {
private:
    HANDLE in = INVALID_HANDLE_VALUE;
    HANDLE out = INVALID_HANDLE_VALUE;

    std::wstring inName; // windows api
    std::wstring outName;  // windows api

public:
    Channel(const std::wstring& name);
    ~Channel();

    bool Open();
    bool Connect();
    void Close();

    bool SendPacket(const Packet& pkt);
    bool ReceivePacket(Packet& pkt);
};
