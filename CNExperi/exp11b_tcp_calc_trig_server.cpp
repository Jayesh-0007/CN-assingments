// Experiment 11b: TCP Trigonometry Calculator (Server)
// Windows: g++ exp11b_tcp_calc_trig_server.cpp -lws2_32 -o server
#include <iostream>
#include <sstream>
#include <string>
#include <cmath>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8083);

    bind(srv, (sockaddr*)&addr, sizeof(addr));
    listen(srv, 1);
    cout << "Trigonometry Calculator Server listening on port 8083...\n";

    int cli = accept(srv, NULL, NULL);
    char buf[256] = {0};
    int n = recv(cli, buf, sizeof(buf) - 1, 0);
    if (n > 0) {
        string func;
        double deg, res = 0;
        stringstream ss(buf);
        ss >> func >> deg;

        const double PI = 3.14159265358979323846;
        double rad = deg * PI / 180.0;
        string reply;

        if (func == "sin") res = sin(rad);
        else if (func == "cos") res = cos(rad);
        else if (func == "tan") res = tan(rad);
        else reply = "Error: Use sin, cos, or tan";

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
