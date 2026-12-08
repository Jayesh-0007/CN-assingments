// Experiment 6: Go-Back-N Sliding Window Protocol - Receiver (Peer 2)
// Windows: g++ exp06_go_back_n_receiver.cpp -lws2_32 -o rx6
// Wireshark filter: udp.port == 9006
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
    addr.sin_port = htons(9006);

    bind(sock, (sockaddr*)&addr, sizeof(addr));
    cout << "Go-Back-N Receiver listening on UDP port 9006...\n";

    int expected = 1;
    char buf[128];
    int len = sizeof(cli);

    while (true) {
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
        if (n <= 0) break;
        buf[n] = '\0';
        if (string(buf) == "DONE") { cout << "Transmission complete.\n"; break; }

        int f = 0;
        sscanf(buf, "FRAME %d", &f);

        if (rand() % 5 == 0) { // Simulate 20% packet loss
            cout << "Simulated drop of Frame " << f << "\n";
            continue;
        }

        if (f == expected) {
            cout << "Accepted Frame " << f << " -> sending ACK " << f << "\n";
            string ack = "ACK " + to_string(f);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
            expected++;
        } else {
            cout << "Out-of-order Frame " << f << " (expected " << expected << ") -> discarded, ACK " << (expected - 1) << "\n";
            string ack = "ACK " + to_string(expected - 1);
            sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
        }
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
