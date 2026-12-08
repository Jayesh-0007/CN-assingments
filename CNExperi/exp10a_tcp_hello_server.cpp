// Experiment 10a: TCP Say Hello (Server)
// Windows: g++ exp10a_tcp_hello_server.cpp -lws2_32 -o server
#include <iostream>
#include <cstring>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    bind(srv, (sockaddr*)&addr, sizeof(addr));
    listen(srv, 1);
    cout << "TCP Server waiting on port 8080...\n";

    int cli = accept(srv, NULL, NULL);
    char buf[1024] = {0};
    int n = recv(cli, buf, sizeof(buf) - 1, 0);
    if (n > 0) cout << "Client says: " << buf << "\n";

    const char* reply = "Hello from Server!";
    send(cli, reply, strlen(reply), 0);

    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
