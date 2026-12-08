// Experiment 10b: TCP File Transfer (Server - receives file)
// Windows: g++ exp10b_tcp_file_server.cpp -lws2_32 -o server
#include <iostream>
#include <fstream>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8081);

    bind(srv, (sockaddr*)&addr, sizeof(addr));
    listen(srv, 1);
    cout << "TCP File Server listening on port 8081...\n";

    int cli = accept(srv, NULL, NULL);
    ofstream out("received_file.txt", ios::binary);
    char buf[4096];
    int n;
    while ((n = recv(cli, buf, sizeof(buf), 0)) > 0) {
        out.write(buf, n);
    }
    cout << "File received and saved as received_file.txt\n";

    out.close();
    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
