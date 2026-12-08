// Experiment 5: One-Bit Sliding Window ARQ - Sender (Peer 1)
// Windows: g++ exp05_one_bit_arq_sender.cpp -lws2_32 -o tx5
// Wireshark filter: udp.port == 9005
#include <iostream>
#include <string>
#include <cstdio>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int totalFrames;
    cout << "Enter number of frames to send: ";
    cin >> totalFrames;

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    DWORD timeout = 1000;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&timeout, sizeof(timeout));

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(9005);

    int seq = 0, frame = 1;
    char buf[128];
    int len = sizeof(srv);

    while (frame <= totalFrames) {
        string pkt = "FRAME " + to_string(frame) + " SEQ " + to_string(seq);
        cout << "Sending: " << pkt << "\n";
        sendto(sock, pkt.c_str(), (int)pkt.size(), 0, (sockaddr*)&srv, sizeof(srv));

        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&srv, &len);
        if (n > 0) {
            buf[n] = '\0';
            int ackSeq = -1;
            sscanf(buf, "ACK %d", &ackSeq);
            if (ackSeq == 1 - seq) {
                cout << "Received: " << buf << "\n";
                seq = 1 - seq;
                frame++;
            }
        } else {
            cout << "Timeout! Retransmitting Frame " << frame << "...\n";
        }
    }

    sendto(sock, "DONE", 4, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "All frames sent!\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
