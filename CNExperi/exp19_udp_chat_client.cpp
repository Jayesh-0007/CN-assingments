// Experiment 19: UDP Multithreaded Chat (Client)
// Windows: g++ exp19_udp_chat_client.cpp -lws2_32 -o client
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

DWORD WINAPI receiveLoop(LPVOID arg) {
    int sock = *(int*)arg;
    char buf[1024];
    sockaddr_in from{};
    int len = sizeof(from);
    while (true) {
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&from, &len);
        if (n <= 0) break;
        buf[n] = '\0';
        cout << "\nServer: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = inet_addr("127.0.0.1");
    srv.sin_port = htons(8087);

    // Bind local ephemeral port so receiveLoop can listen immediately
    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = 0;
    bind(sock, (sockaddr*)&local, sizeof(local));

    cout << "UDP Chat Client ready! Type messages (type 'exit' to quit).\n";

    CreateThread(NULL, 0, receiveLoop, &sock, 0, NULL);

    string msg;
    while (true) {
        cout << "You: ";
        getline(cin, msg);
        if (msg == "exit") break;
        sendto(sock, msg.c_str(), (int)msg.size(), 0, (sockaddr*)&srv, sizeof(srv));
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
