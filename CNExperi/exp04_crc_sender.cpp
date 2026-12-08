// Experiment 4: CRC Error Detection - Sender (Peer 1)
// Windows: g++ exp04_crc_sender.cpp -lws2_32 -o tx4
// Wireshark filter: udp.port == 9004
#include <iostream>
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
    string data, gen;
    cout << "Enter binary data (e.g., 1101011011): ";
    cin >> data;
    cout << "Enter generator (e.g., 10011): ";
    cin >> gen;

    string crc = xorDiv(data + string(gen.size() - 1, '0'), gen);
    string codeword = data + crc;
    cout << "CRC: " << crc << " | Codeword: " << codeword << "\n";

    int flip;
    cout << "Flip bit position (1-" << codeword.size() << ", or 0 for none): ";
    cin >> flip;
    if (flip >= 1 && flip <= (int)codeword.size())
        codeword[flip - 1] = (codeword[flip - 1] == '0') ? '1' : '0';

    string payload = codeword + " " + gen;
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(9004);

    sendto(sock, payload.c_str(), (int)payload.size(), 0, (sockaddr*)&srv, sizeof(srv));

    char buf[128] = {0};
    int len = sizeof(srv);
    int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&srv, &len);
    if (n > 0) cout << "Receiver replied: " << buf << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
