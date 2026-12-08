// Experiment 11b: TCP Trigonometry Calculator (Client)
// Windows: g++ exp11b_tcp_calc_trig_client.cpp -lws2_32 -o client
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(8083);

    if (connect(sock, (sockaddr*)&srv, sizeof(srv)) < 0) {
        cout << "Connection failed!\n";
        return 1;
    }

    string expr;
    cout << "Enter function and angle in degrees (e.g., sin 30): ";
    getline(cin, expr);
    send(sock, expr.c_str(), (int)expr.size(), 0);

    char buf[256] = {0};
    int n = recv(sock, buf, sizeof(buf) - 1, 0);
    if (n > 0) cout << "Result = " << buf << "\n";

    closesocket(sock);
    WSACleanup();
    return 0;
}
