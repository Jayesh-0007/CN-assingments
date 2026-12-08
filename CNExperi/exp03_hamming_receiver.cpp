// Experiment 3: Hamming Code (12,8) Error Detection & Correction - Receiver (Peer 2)
// Windows: g++ exp03_hamming_receiver.cpp -lws2_32 -o rx3
// Wireshark filter: udp.port == 9003
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9003);

    bind(sock, (sockaddr*)&addr, sizeof(addr));
    cout << "Hamming Receiver listening on UDP port 9003...\n";

    char buf[64] = {0};
    int len = sizeof(cli);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
    if (n >= 12) {
        int h[13] = {0};
        for (int i = 1; i <= 12; i++) h[i] = buf[i - 1] - '0';
        cout << "Received 12-bit code: " << string(buf, 12) << "\n";

        int syndrome = 0;
        for (int p = 1; p <= 8; p *= 2) {
            int parity = 0;
            for (int i = 1; i <= 12; i++)
                if (i & p) parity ^= h[i];
            if (parity != 0) syndrome += p;
        }

        string reply;
        if (syndrome == 0) {
            cout << "No error detected.\n";
            reply = "ACK: No error";
        } else {
            cout << "Error detected at bit position: " << syndrome << " -> correcting.\n";
            h[syndrome] ^= 1;
            reply = "ACK: Corrected bit " + to_string(syndrome);
        }

        int dataPos[8] = {3, 5, 6, 7, 9, 10, 11, 12};
        int decoded = 0;
        for (int i = 0; i < 8; i++) decoded = (decoded << 1) | h[dataPos[i]];
        cout << "Decoded ASCII character: " << (char)decoded << "\n";

        sendto(sock, reply.c_str(), (int)reply.size(), 0, (sockaddr*)&cli, len);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
