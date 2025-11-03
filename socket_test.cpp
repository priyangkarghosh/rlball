#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#pragma comment(lib,"ws2_32.lib")

int main() {
    std::cout << "[TEST] Starting minimal socket diag\n";
    WSADATA wsa; WSAStartup(MAKEWORD(2,2), &wsa);

    SOCKET s = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{}; addr.sin_family = AF_INET;
    addr.sin_port = htons(5555);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    bind(s, (sockaddr*)&addr, sizeof(addr));
    listen(s, 1);

    std::cout << "[TEST] Waiting for client...\n"; std::cout.flush();
    SOCKET c = accept(s, nullptr, nullptr);
    std::cout << "[TEST] accept() done, handle=" << c << "\n"; std::cout.flush();

    char buf[256];
    int n = recv(c, buf, sizeof(buf)-1, 0);
    std::cout << "[TEST] recv returned " << n << "\n"; std::cout.flush();

    if (n > 0) { buf[n]=0; std::cout << "[TEST] Got: " << buf << "\n"; }
    closesocket(c); closesocket(s); WSACleanup();
}
