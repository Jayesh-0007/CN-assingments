// Experiment 7: Selective Repeat Sliding Window Protocol - Sender (Peer 1)
// Windows: g++ exp07_selective_repeat_sender.cpp -lws2_32 -o tx7
// Wireshark filter: udp.port == 9007
#include <iostream>
#include <vector>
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
    srv.sin_port = htons(9007);

    vector<bool> acked(totalFrames + 1, false);
    int base = 1;
    char buf[128];
    int len = sizeof(srv);

    while (base <= totalFrames) {
        int end = min(base + winSize - 1, totalFrames);
        cout << "\nWindow [" << base << " .. " << end << "]\n";

        int sentCount = 0;
        for (int f = base; f <= end; f++) {
            if (acked[f]) continue;
            string pkt = "FRAME " + to_string(f);
            cout << "  Sending " << pkt << "\n";
            sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&srv, sizeof(srv));
            sentCount++;
        }

        for (int i = 0; i < sentCount; i++) {
            int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&srv, &len);
            if (n <= 0) break;
            buf[n] = '\0';
            int f = 0;
            if (sscanf(buf, "ACK %d", &f) == 1 && f >= 1 && f <= totalFrames) {
                acked[f] = true;
                cout << "  Received " << buf << "\n";
            } else {
                cout << "  Received " << buf << " (will retransmit)\n";
            }
        }

        while (base <= totalFrames && acked[base]) base++;
    }

    sendto(sock, "DONE", 4, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "All frames sent using Selective Repeat!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
