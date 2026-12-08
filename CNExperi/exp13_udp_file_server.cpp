// Experiment 13: UDP File Transfer for Script/Text/Audio/Video (Server)
// Windows: g++ exp13_udp_file_server.cpp -lws2_32 -o server
#include <iostream>
#include <fstream>
#include <cstring>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    string outName;
    cout << "Enter output filename (e.g., recv.txt / recv.py / recv.mp3 / recv.mp4): ";
    cin >> outName;

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8085);

    bind(sock, (sockaddr*)&addr, sizeof(addr));
    cout << "UDP File Server listening on port 8085...\n";

    ofstream out(outName.c_str(), ios::binary);
    char buf[1024];
    int len = sizeof(cli);
    long long total = 0;

    while (true) {
        int n = recvfrom(sock, buf, sizeof(buf), 0, (sockaddr*)&cli, &len);
        if (n <= 0) break;
        if (n == 3 && memcmp(buf, "EOF", 3) == 0) break;
        out.write(buf, n);
        total += n;
    }

    cout << "Received " << total << " bytes -> saved to " << outName << "\n";
    out.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
