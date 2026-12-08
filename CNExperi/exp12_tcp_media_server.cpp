// Experiment 12: TCP Audio / Video File Transfer (Server - receives media file)
// Windows: g++ exp12_tcp_media_server.cpp -lws2_32 -o server
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    string outName;
    cout << "Enter output filename (e.g., recv_audio.mp3 or recv_video.mp4): ";
    cin >> outName;

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8084);

    bind(srv, (sockaddr*)&addr, sizeof(addr));
    listen(srv, 1);
    cout << "TCP Media Server listening on port 8084...\n";

    int cli = accept(srv, NULL, NULL);
    ofstream out(outName.c_str(), ios::binary);
    char buf[4096];
    int n;
    long long total = 0;
    while ((n = recv(cli, buf, sizeof(buf), 0)) > 0) {
        out.write(buf, n);
        total += n;
    }
    cout << "Received " << total << " bytes -> saved to " << outName << "\n";

    out.close();
    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
