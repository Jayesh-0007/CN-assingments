// Experiment 3: Hamming Code (12,8) Error Detection & Correction - Sender (Peer 1)
// Windows: g++ exp03_hamming_sender.cpp -lws2_32 -o tx3
// Wireshark filter: udp.port == 9003
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    char ch;
    cout << "Enter an ASCII character to send: ";
    cin >> ch;

    int ascii = (unsigned char)ch;
    int h[13] = {0};
    int dataPos[8] = {3, 5, 6, 7, 9, 10, 11, 12};
    for (int i = 0; i < 8; i++)
        h[dataPos[i]] = (ascii >> (7 - i)) & 1;

    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;
        for (int i = 1; i <= 12; i++)
            if (i & p) parity ^= h[i];
        h[p] = parity;
    }

    int errPos;
    cout << "Enter bit position to flip (1-12, or 0 for no error): ";
    cin >> errPos;
    if (errPos >= 1 && errPos <= 12) h[errPos] ^= 1;

    string code;
    for (int i = 1; i <= 12; i++) code += char('0' + h[i]);
    cout << "Sending 12-bit Hamming code: " << code << "\n";

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(9003);

    sendto(sock, code.c_str(), (int)code.size(), 0, (sockaddr*)&srv, sizeof(srv));

    char buf[128] = {0};
    int len = sizeof(srv);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&srv, &len);
    if (n > 0) cout << "Receiver replied: " << buf << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
