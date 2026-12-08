// Experiment 12: TCP Audio / Video File Transfer (Client - sends media file)
// Windows: g++ exp12_tcp_media_client.cpp -lws2_32 -o client
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    string inName;
    cout << "Enter audio/video file to send (e.g., song.mp3 or clip.mp4): ";
    cin >> inName;

    ifstream in(inName.c_str(), ios::binary);
    if (!in) {
        cout << "Cannot open file!\n";
        return 1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(8084);

    if (connect(sock, (sockaddr*)&srv, sizeof(srv)) < 0) {
        cout << "Connection failed!\n";
        return 1;
    }

    char buf[4096];
    long long total = 0;
    while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
        int bytes = (int)in.gcount();
        send(sock, buf, bytes, 0);
        total += bytes;
    }
    cout << "Sent " << total << " bytes.\n";

    in.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
