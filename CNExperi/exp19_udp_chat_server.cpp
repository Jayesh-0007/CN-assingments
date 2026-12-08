// Experiment 19: UDP Multithreaded Chat (Server)
// Windows: g++ exp19_udp_chat_server.cpp -lws2_32 -o server
#include <iostream>
#include <string>
#include <winsock2.h>
using namespace std;

sockaddr_in cliAddr{};
bool hasClient = false;

DWORD WINAPI receiveLoop(LPVOID arg) {
    int sock = *(int*)arg;
    char buf[1024];
    int len = sizeof(cliAddr);
    while (true) {
        int n = recvfrom(sock, buf, sizeof(buf) - 1, 0, (sockaddr*)&cliAddr, &len);
        if (n <= 0) break;
        hasClient = true;
        buf[n] = '\0';
        cout << "\nClient: " << buf << "\nYou: " << flush;
    }
    return 0;
}

int main() {
    WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8087);

    bind(sock, (sockaddr*)&addr, sizeof(addr));
    cout << "UDP Chat Server listening on port 8087 (wait for client's first message)...\n";

    CreateThread(NULL, 0, receiveLoop, &sock, 0, NULL);

    string msg;
    while (true) {
        cout << "You: ";
        getline(cin, msg);
        if (msg == "exit") break;
        if (hasClient)
            sendto(sock, msg.c_str(), (int)msg.size(), 0, (sockaddr*)&cliAddr, sizeof(cliAddr));
        else
            cout << "(Waiting for client to send a message first)\n";
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}
