// Experiment 5: One-Bit Sliding Window ARQ - Receiver (Peer 2)
// Windows: g++ exp05_one_bit_arq_receiver.cpp -lws2_32 -o rx5
// Wireshark filter: udp.port == 9005
#include <iostream>
#include <sstream>
#include <string>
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
    addr.sin_port = htons(9005);

    bind(sock, (sockaddr*)&addr, sizeof(addr));
    cout << "One-Bit ARQ Receiver listening on UDP port 9005...\n";

    int expectedSeq = 0;
    char buf[128];
    int len = sizeof(cli);

    while (true) {
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
        if (n <= 0) break;
        buf[n] = '\0';
        if (string(buf) == "DONE") { cout << "Transmission complete.\n"; break; }

        int frameNo, seq;
        sscanf(buf, "FRAME %d SEQ %d", &frameNo, &seq);

        if (rand() % 4 == 0) { // Simulate 25% ACK/Frame loss
            cout << "Simulated drop of Frame " << frameNo << " (Seq=" << seq << ")\n";
            continue;
        }

        if (seq == expectedSeq) {
            cout << "Accepted Frame " << frameNo << " (Seq=" << seq << ")\n";
            expectedSeq = 1 - expectedSeq;
        } else {
            cout << "Duplicate Frame " << frameNo << " (Seq=" << seq << "), re-sending ACK\n";
        }

        string ack = "ACK " + to_string(expectedSeq);
        sendto(sock, ack.c_str(), (int)ack.size(), 0, (sockaddr*)&cli, len);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
