#include "environment/pipeline/channel.hpp"

Channel::Channel(const std::wstring& name)
    : inName(L"\\\\.\\pipe\\" + name + L"_in"),
      outName(L"\\\\.\\pipe\\" + name + L"_out") {}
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
    if (outPipe == INVALID_HANDLE_VALUE) {
        std::cerr << "[ERROR] SendPacket: outPipe is invalid\n";
        return false;
    }

    DWORD written;
    
    // Write header
    if (!WriteFile(outPipe, &pkt.header, sizeof(pkt.header), &written, nullptr)) {
        std::cerr << "[ERROR] WriteFile (header) failed: " << GetLastError() << "\n";
        return false;
    }
    if (written != sizeof(pkt.header)) {
        std::cerr << "[ERROR] Incomplete header write: " << written << "/" << sizeof(pkt.header) << "\n";
        return false;
    }
    
    // Write payload
    if (!pkt.payload.empty()) {
        DWORD payloadSize = static_cast<DWORD>(pkt.payload.size());
        if (!WriteFile(outPipe, pkt.payload.data(), payloadSize, &written, nullptr)) {
            std::cerr << "[ERROR] WriteFile (payload) failed: " << GetLastError() << "\n";
            return false;
        }
        if (written != payloadSize) {
            std::cerr << "[ERROR] Incomplete payload write: " << written << "/" << payloadSize << "\n";
            return false;
        }
    }
    
    // Flush to ensure data is sent immediately
    FlushFileBuffers(outPipe);
    return true;
}

bool Channel::ReceivePacket(Packet& pkt) {
    if (inPipe == INVALID_HANDLE_VALUE) {
        std::cerr << "[ERROR] ReceivePacket: inPipe is invalid\n";
        return false;
    }

    DWORD read;
    
    // Read header
    if (!ReadFile(inPipe, &pkt.header, sizeof(pkt.header), &read, nullptr)) {
        std::cerr << "[ERROR] ReadFile (header) failed: " << GetLastError() << "\n";
        return false;
    }
    if (read != sizeof(pkt.header)) {
        std::cerr << "[ERROR] Incomplete header read: " << read << "/" << sizeof(pkt.header) << "\n";
        return false;
    }
    
    // Read payload
    pkt.payload.resize(pkt.header.size);
    if (pkt.header.size > 0) {
        if (!ReadFile(inPipe, pkt.payload.data(), pkt.header.size, &read, nullptr)) {
            std::cerr << "[ERROR] ReadFile (payload) failed: " << GetLastError() << "\n";
            return false;
        }
        if (read != pkt.header.size) {
            std::cerr << "[ERROR] Incomplete payload read: " << read << "/" << pkt.header.size << "\n";
            return false;
        }
    }
    
    return true;
}