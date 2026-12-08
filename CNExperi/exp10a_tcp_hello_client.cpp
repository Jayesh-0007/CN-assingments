// Experiment 10a: TCP Say Hello (Client)
// Windows: g++ exp10a_tcp_hello_client.cpp -lws2_32 -o client
#include <iostream>
#include <cstring>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(8080);

    if (connect(sock, (sockaddr*)&srv, sizeof(srv)) < 0) {
        cout << "Connection failed!\n";
        return 1;
    }

    const char* msg = "Hello from Client!";
    send(sock, msg, strlen(msg), 0);

    char buf[1024] = {0};
    int n = recv(sock, buf, sizeof(buf) - 1, 0);
    if (n > 0) cout << "Server says: " << buf << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
