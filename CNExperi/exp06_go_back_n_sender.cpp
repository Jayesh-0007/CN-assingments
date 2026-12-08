// Experiment 6: Go-Back-N Sliding Window Protocol - Sender (Peer 1)
// Windows: g++ exp06_go_back_n_sender.cpp -lws2_32 -o tx6
// Wireshark filter: udp.port == 9006
#include <iostream>
#include <string>
#include <cstdio>
#include <algorithm>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int totalFrames, winSize;
    cout << "Enter total frames: "; cin >> totalFrames;
    cout << "Enter window size: ";  cin >> winSize;

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    DWORD timeout = 800;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(9006);

    int base = 1;
    char buf[128];
    int len = sizeof(srv);

    while (base <= totalFrames) {
        int end = min(base + winSize - 1, totalFrames);
        cout << "\nSending window [" << base << " .. " << end << "]\n";
        for (int f = base; f <= end; f++) {
            string pkt = "FRAME " + to_string(f);
            sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&srv, sizeof(srv));
        }

        int ackUpTo = base - 1;
        for (int i = base; i <= end; i++) {
            int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&srv, &len);
            if (n <= 0) break;
            buf[n] = '\0';
            int a = 0;
            sscanf(buf, "ACK %d", &a);
            if (a > ackUpTo) ackUpTo = a;
            cout << "  Received " << buf << "\n";
        }

        if (ackUpTo < end)
            cout << "Timeout/Loss! Going back to Frame " << (ackUpTo + 1) << "\n";
        base = ackUpTo + 1;
    }

    sendto(sock, "DONE", 4, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "All frames sent using Go-Back-N!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
