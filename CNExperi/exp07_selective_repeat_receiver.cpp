// Experiment 7: Selective Repeat Sliding Window Protocol - Receiver (Peer 2)
// Windows: g++ exp07_selective_repeat_receiver.cpp -lws2_32 -o rx7
// Wireshark filter: udp.port == 9007
#include <iostream>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    srand((unsigned)time(NULL));
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9007);

    bind(sock, (sockaddr*)&addr, sizeof(addr));
    cout << "Selective Repeat Receiver listening on UDP port 9007...\n";

    char buf[128];
    int len = sizeof(cli);

    while (true) {
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
        if (n <= 0) break;
        buf[n] = '\0';
        if (string(buf) == "DONE") { cout << "Transmission complete.\n"; break; }

        int f = 0;
        sscanf(buf, "FRAME %d", &f);

        if (rand() % 4 == 0) { // Simulate 25% loss -> send NACK
            cout << "Frame " << f << " corrupted/lost -> sending NACK " << f << "\n";
            string nack = "NACK " + to_string(f);
            sendto(sock, nack.c_str(), (int)nack.size(), 0, (sockaddr*)&cli, len);
        } else {
            cout << "Buffered/Accepted Frame " << f << " -> sending ACK " << f << "\n";
            string ack = "ACK " + to_string(f);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
