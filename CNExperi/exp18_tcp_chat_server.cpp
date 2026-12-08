// Experiment 18: TCP Multithreaded Chat (Server)
// Windows: g++ exp18_tcp_chat_server.cpp -lws2_32 -o server
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

DWORD WINAPI receiveLoop(LPVOID arg) {
    int sock = *(int*)arg;
    char buf[1024];
    while (true) {
        int n = recv(sock, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            cout << "\nClient disconnected.\n";
            break;
        }
        buf[n] = '\0';
        cout << "\nClient: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int srv = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8086);

    bind(srv, (sockaddr*)&addr, sizeof(addr));
    listen(srv, 1);
    cout << "TCP Chat Server waiting on port 8086...\n";

    int cli = accept(srv, NULL, NULL);
    cout << "Client connected! Type messages (type 'exit' to quit).\n";

    CreateThread(NULL, 0, receiveLoop, &cli, 0, NULL);

    string msg;
    while (true) {
        cout << "You: ";
        getline(cin, msg);
        if (msg == "exit") break;
        send(cli, msg.c_str(), (int)msg.size(), 0);
    }

    closesocket(cli);
    closesocket(srv);
    WSACleanup();
    return 0;
}
