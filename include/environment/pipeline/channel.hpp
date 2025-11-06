#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#define NOMINMAX
#define NODRAWTEXT
#define NOCOMM
#define NOSERVICE
#define NOHELP
#define NOMCX

#include <windows.h>
#include <string>
#include <iostream>
#include "environment/pipeline/packet.hpp"

class Channel {
private:
    std::wstring inName; // windows api
    std::wstring outName;  // windows api
    HANDLE inPipe = INVALID_HANDLE_VALUE;
    HANDLE outPipe = INVALID_HANDLE_VALUE;
public:
    Channel(const std::wstring& name);
    ~Channel();
    
    bool Open();
    bool Connect();
    void Close();
    
    bool SendPacket(const Packet& pkt);
    bool ReceivePacket(Packet& pkt);
};