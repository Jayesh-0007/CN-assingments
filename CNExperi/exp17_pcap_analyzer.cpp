// Experiment 17: Analyze Ethernet, IPv4, TCP, and UDP Packet Formats from a Wireshark .pcap file
// Export capture in Wireshark as: File -> Save As -> "Wireshark/tcpdump/... - pcap (*.pcap)"
#include <iostream>
#include <fstream>
#include <vector>
#include <iomanip>
#include <cstdint>
using namespace std;

uint16_t read16BE(const uint8_t* p) { return (uint16_t)((p[0] << 8) | p[1]); }
uint32_t read32LE(const uint8_t* p) {
    return (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24));
}

void printMAC(const uint8_t* p) {
    for (int i = 0; i < 6; i++)
        cout << hex << setw(2) << setfill('0') << (int)p[i] << (i < 5 ? ":" : "");
    cout << dec;
}

void printIP(const uint8_t* p) {
    cout << (int)p[0] << "." << (int)p[1] << "." << (int)p[2] << "." << (int)p[3];
}

int main() {
    string filename;
    cout << "Enter .pcap file name: ";
    cin >> filename;

    ifstream in(filename.c_str(), ios::binary);
    if (!in) {
        cout << "Cannot open file!\n";
        return 1;
    }

    uint8_t globalHdr[24];
    if (!in.read((char*)globalHdr, 24)) {
        cout << "Invalid pcap file!\n";
        return 1;
    }

    int pktNo = 0;
    uint8_t pktHdr[16];
    while (in.read((char*)pktHdr, 16)) {
        uint32_t inclLen = read32LE(pktHdr + 8);
        vector<uint8_t> data(inclLen);
        if (!in.read((char*)data.data(), inclLen)) break;
        pktNo++;

        if (inclLen < 14) continue;
        cout << "\n=== Packet #" << pktNo << " (" << inclLen << " bytes) ===\n";

        // 1. Ethernet Header (14 bytes)
        cout << "[Ethernet] Dst MAC: "; printMAC(&data[0]);
        cout << " | Src MAC: "; printMAC(&data[6]);
        uint16_t etherType = read16BE(&data[12]);
        cout << " | Type: 0x" << hex << setw(4) << setfill('0') << etherType << dec << "\n";

        if (etherType != 0x0800 || inclLen < 34) continue; // Not IPv4

        // 2. IPv4 Header
        const uint8_t* ip = &data[14];
        int ihl = (ip[0] & 0x0F) * 4;
        uint8_t proto = ip[9];
        cout << "[IPv4]     Src IP: "; printIP(ip + 12);
        cout << " | Dst IP: "; printIP(ip + 16);
        cout << " | Protocol: " << (int)proto << "\n";

        if (inclLen < (uint32_t)(14 + ihl + 8)) continue;
        const uint8_t* l4 = ip + ihl;

        // 3. TCP (6) or 4. UDP (17)
        if (proto == 6 && inclLen >= (uint32_t)(14 + ihl + 20)) {
            cout << "[TCP]      Src Port: " << read16BE(l4)
                 << " | Dst Port: " << read16BE(l4 + 2) << "\n";
        } else if (proto == 17) {
            cout << "[UDP]      Src Port: " << read16BE(l4)
                 << " | Dst Port: " << read16BE(l4 + 2)
                 << " | Length: " << read16BE(l4 + 4) << "\n";
        }
    }
    return 0;
}
