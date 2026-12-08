// Experiment 10b: TCP File Transfer (Client - sends file)
// Windows: g++ exp10b_tcp_file_client.cpp -lws2_32 -o client
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
using namespace std;

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    string filename;
    cout << "Enter file name to send: ";
    cin >> filename;

    ifstream in(filename.c_str(), ios::binary);
    if (!in) {
        cout << "Cannot open file!\n";
        return 1;
    }

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(8081);

    if (connect(sock, (sockaddr*)&srv, sizeof(srv)) < 0) {
        cout << "Connection failed!\n";
        return 1;
    }

    char buf[4096];
    while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
        send(sock, buf, (int)in.gcount(), 0);
    }
    cout << "File sent successfully.\n";

    in.close();
    closesocket(sock);
    WSACleanup();
    return 0;
}
