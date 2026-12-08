// Experiment 4: CRC Error Detection - Receiver (Peer 2)
// Windows: g++ exp04_crc_receiver.cpp -lws2_32 -o rx4
// Wireshark filter: udp.port == 9004
#include <iostream>
#include <sstream>
#include <string>
#include <winsock2.h>
using namespace std;

string xorDiv(string data, const string& gen) {
    int n = data.size(), m = gen.size();
    for (int i = 0; i <= n - m; i++) {
        if (data[i] == '1') {
            for (int j = 0; j < m; j++)
                data[i + j] = (data[i + j] == gen[j]) ? '0' : '1';
        }
    }
    return data.substr(n - m + 1);
}

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{}, cli{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(9004);

    bind(sock, (sockaddr*)&addr, sizeof(addr));
    cout << "CRC Receiver listening on UDP port 9004...\n";

    char buf[512] = {0};
    int len = sizeof(cli);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cli, &len);
    if (n > 0) {
        string frame, gen;
        stringstream ss(buf);
        ss >> frame >> gen;

        string rem = xorDiv(frame, gen);
        bool err = (rem.find('1') != string::npos);
        cout << "Received Frame: " << frame << " | Remainder: " << rem << "\n";

        string reply = err ? "NACK: Error Detected" : "ACK: No Error";
        cout << reply << "\n";
        sendto(sock, reply.c_str(), (int)reply.size(), 0, (sockaddr*)&cli, len);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
