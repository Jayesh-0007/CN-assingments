// Experiment 13: UDP File Transfer for Script/Text/Audio/Video (Client)
// Windows: g++ exp13_udp_file_client.cpp -lws2_32 -o client
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    string inName;
    cout << "Enter file to send (script/text/audio/video): ";
    cin >> inName;

    ifstream in(inName.c_str(), ios::binary);
    if (!in) {
        cout << "Cannot open file!\n";
        return 1;
    }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(8085);

    char buf[1024];
    long long total = 0;
    while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
        int bytes = (int)in.gcount();
        sendto(sock, buf, bytes, 0, (sockaddr*)&srv, sizeof(srv));
        total += bytes;
    }
    sendto(sock, "EOF", 3, 0, (sockaddr*)&srv, sizeof(srv));
    cout << "Sent " << total << " bytes via UDP.\n";

    in.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
