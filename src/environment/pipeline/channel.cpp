#include "environment/pipeline/channel.hpp"
#include <iostream>
#include <cstring>
#include <winsock2.h>
#include <ws2tcpip.h>

#define MAX_ATTEMPTS 100
#define TIMEOUT 5000

Channel::Channel(
    uint16_t port, 
    bool server
) : port(port), 
    server(server),
    socket_(INVALID_SOCKET)
{
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "[ERROR] WSAStartup failed\n";
    }
#endif
}

Channel::~Channel() {
    Close();
#ifdef _WIN32
    WSACleanup();
#endif
}

bool Channel::Open() {
    try {
        socket_ = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (socket_ == INVALID_SOCKET) {
            std::cerr << "[ERROR] Socket creation failed\n";
            return false;
        }

        if (server) {
            int opt = 1;
            setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

            sockaddr_in addr{};
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
            addr.sin_port = htons(port);

            if (bind(socket_, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
                std::cerr << "[ERROR] Bind failed on port " << port << "\n";
                this->Close();
                return false;
            }

            if (listen(socket_, 1) == SOCKET_ERROR) {
                std::cerr << "[ERROR] Listen failed\n";
                this->Close();
                return false;
            }

            std::cout << "[INFO] Server listening on port " << port << "\n";
        } else std::cout << "[INFO] Client socket created, ready to connect\n";
        return true;
    } catch (...) { return false; }
}

bool Channel::Connect() {
    if (!socket_) {
        std::cerr << "[ERROR] Create socket using Open() first...\n";
        return false;
    }

    if (server) {
        std::cout << "[INFO] Waiting for client connection...\n";
        sockaddr_in clientAddr{};
        socklen_t addrLen = sizeof(clientAddr);
        SOCKET client = accept(socket_, (sockaddr*)&clientAddr, &addrLen);
        if (client == INVALID_SOCKET) {
            std::cerr << "[ERROR] Accept failed\n";
            return false;
        }

        closesocket(socket_);  // close listener
        socket_ = client;      // use accepted socket as main
        std::cout << "[INFO] Connected to client\n";
    } 
    
    else {
        sockaddr_in serverAddr{};
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        serverAddr.sin_port = htons(port);

        std::cout << "[INFO] Connecting to server...\n";
        for (int i = 0; i < MAX_ATTEMPTS; i++) {
            if (connect(socket_, (sockaddr*)&serverAddr, sizeof(serverAddr)) != SOCKET_ERROR) {
                std::cout << "[INFO] Connected to server\n";
                break;
            }

            Sleep(100); // 100 ms retry
        }
    }

    // turn off packet batching
    int flag = 1;
    if (setsockopt(socket_, IPPROTO_TCP, TCP_NODELAY, (char*)&flag, sizeof(flag)) == SOCKET_ERROR)
        std::cerr << "[WARNING] Failed to set TCP_NODELAY\n";

    // timeout
    int timeout = TIMEOUT; // ms
    setsockopt(socket_, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));
    return true;
}

void Channel::Close() {
    if (socket_ == INVALID_SOCKET) return;
    
    closesocket(socket_);
    socket_ = INVALID_SOCKET;
}

bool Channel::SendPacket(const Packet& pkt) {
    if (socket_ == INVALID_SOCKET) return false;

    // write header
    PacketHeader netHeader;
    netHeader.type = htonl(pkt.header.type);
    netHeader.size = htonl(pkt.header.size);

    const char* headerPtr = reinterpret_cast<const char*>(&netHeader);
    size_t sent = 0;
    while (sent < sizeof(netHeader)) {
        int n = send(socket_, headerPtr + sent, sizeof(netHeader) - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }

    // write payload
    sent = 0;
    while (sent < pkt.payload.size()) {
        int n = send(socket_, (const char*)pkt.payload.data() + sent, pkt.payload.size() - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }

    return true;
}

bool Channel::ReceivePacket(Packet& pkt) {
    if (socket_ == INVALID_SOCKET) return false;

    // receive header
    PacketHeader header{};
    char* headerPtr = reinterpret_cast<char*>(&header);
    size_t received = 0;
    while (received < sizeof(header)) {
        int n = recv(socket_, headerPtr + received, sizeof(header) - received, 0);
        if (n <= 0) return false;
        received += n;
    }

    pkt.header.type = ntohl(header.type);
    pkt.header.size = ntohl(header.size);

    // receive payload
    pkt.payload.resize(pkt.header.size);
    received = 0;
    while (received < pkt.header.size) {
        int n = recv(socket_, (char*)pkt.payload.data() + received, pkt.header.size - received, 0);
        if (n <= 0) return false;
        received += n;
    }

    return true;
}
