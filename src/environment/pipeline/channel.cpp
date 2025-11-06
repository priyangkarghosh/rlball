#include "environment/pipeline/channel.hpp"

Channel::Channel(const std::wstring& name) : inName(name + L"_in"), outName(name + L"_out") {}
Channel::~Channel() { this->Close(); }

bool Channel::Open() {
    inPipe = CreateNamedPipeW(
        inName.c_str(),
        PIPE_ACCESS_INBOUND,
        PIPE_TYPE_BYTE | PIPE_WAIT,
        1, 0, 0, 0, nullptr
    );

    outPipe = CreateNamedPipeW(
        outName.c_str(),
        PIPE_ACCESS_OUTBOUND,
        PIPE_TYPE_BYTE | PIPE_WAIT,
        1, 0, 0, 0, nullptr
    );

    if (inPipe == INVALID_HANDLE_VALUE || outPipe == INVALID_HANDLE_VALUE) {
        std::cerr << "[ERROR] Creating channel failed... (" << GetLastError() << ")\n";
        return false;
    }

    return true;
}

bool Channel::Connect() {
    std::cout << "[INFO] Waiting for python connection..." << std::endl;
    if (!ConnectNamedPipe(inPipe, nullptr) && GetLastError() != ERROR_PIPE_CONNECTED) return false;
    if (!ConnectNamedPipe(outPipe, nullptr) && GetLastError() != ERROR_PIPE_CONNECTED) return false;
    std::cout << "[INFO] Connected." << std::endl;
    return true;
}

void Channel::Close() {
    if (inPipe != INVALID_HANDLE_VALUE) {
        CloseHandle(inPipe);
        inPipe = INVALID_HANDLE_VALUE;
    }

    if (outPipe != INVALID_HANDLE_VALUE) {
        CloseHandle(outPipe);
        outPipe = INVALID_HANDLE_VALUE;
    }
}

bool Channel::SendPacket(const Packet& pkt) {
    DWORD written; // # of bytes written

    // write header
    if (!WriteFile(outPipe, &pkt.header, sizeof(pkt.header), &written, nullptr) || written != sizeof(pkt.header))
        return false;

    // write payload
    if (!pkt.payload.empty())
        if (!WriteFile(outPipe, pkt.payload.data(), (DWORD)pkt.payload.size(), &written, nullptr) || written != pkt.payload.size())
            return false;

    return true;
}


bool Channel::ReceivePacket(Packet& pkt) {
    DWORD read; // # of bytes read

    // read header
    if (!ReadFile(inPipe, &pkt.header, sizeof(pkt.header), &read, nullptr) || read != sizeof(pkt.header))
        return false;

    // read payload
    pkt.payload.resize(pkt.header.size);
    if (pkt.header.size > 0)
        if (!ReadFile(inPipe, pkt.payload.data(), pkt.header.size, &read, nullptr) || read != pkt.header.size)
            return false;
            
    return true;
}