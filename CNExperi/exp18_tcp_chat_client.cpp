// Experiment 18: TCP Multithreaded Chat (Client)
// Windows: g++ exp18_tcp_chat_client.cpp -lws2_32 -o client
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
            cout << "\nServer disconnected.\n";
            break;
        }
        buf[n] = '\0';
        cout << "\nServer: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(8086);

    if (connect(sock, (sockaddr*)&srv, sizeof(srv)) < 0) {
        cout << "Connection failed!\n";
        return 1;
    }
    cout << "Connected to TCP Chat Server! Type messages (type 'exit' to quit).\n";

    CreateThread(NULL, 0, receiveLoop, &sock, 0, NULL);

    string msg;
    while (true) {
        cout << "You: ";
        getline(cin, msg);
        if (msg == "exit") break;
        send(sock, msg.c_str(), (int)msg.size(), 0);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
