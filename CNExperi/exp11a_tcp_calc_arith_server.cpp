// Experiment 11a: TCP Arithmetic Calculator (Server)
// Windows: g++ exp11a_tcp_calc_arith_server.cpp -lws2_32 -o server
#include <iostream>
#include <sstream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8082);

    bind(srv, (sockaddr*)&addr, sizeof(addr));
    listen(srv, 1);
    cout << "Arithmetic Calculator Server listening on port 8082...\n";

    int cli = accept(srv, NULL, NULL);
    char buf[256] = {0};
    int n = recv(cli, buf, sizeof(buf) - 1, 0);
    if (n > 0) {
        double a, b, res = 0;
        char op;
        stringstream ss(buf);
        ss >> a >> op >> b;

        string reply;
        if (op == '+') res = a + b;
        else if (op == '-') res = a - b;
        else if (op == '*') res = a * b;
        else if (op == '/') {
            if (b == 0) reply = "Error: Division by zero";
            else res = a / b;
        } else {
            reply = "Error: Unknown operator";
        }

        if (reply.empty()) {
            ostringstream out;
            out << res;
            reply = out.str();
        }
        send(cli, reply.c_str(), (int)reply.size(), 0);
    }

    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
