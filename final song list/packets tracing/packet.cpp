
#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdint>
#include <string>
using namespace std;

#pragma pack(push, 1)

struct PcapHeader {
    uint32_t magic;
    uint16_t major;
    uint16_t minor;
    int32_t timezone;
    uint32_t accuracy;
    uint32_t snaplen;
    uint32_t network;
};

struct PacketHeader {
    uint32_t timestamp;
    uint32_t microseconds;
    uint32_t capturedLength;
    uint32_t originalLength;
};

#pragma pack(pop)

// Read 16-bit network byte order
uint16_t read16(unsigned char *p) {
    return (uint16_t(p[0]) << 8) | p[1];
}

// Read 32-bit network byte order
uint32_t read32(unsigned char *p) {
    return (uint32_t(p[0]) << 24) |
           (uint32_t(p[1]) << 16) |
           (uint32_t(p[2]) << 8) |
           p[3];
}

// Function declarations
void analyzeTCP(unsigned char *p, int length);
void analyzeUDP(unsigned char *p, int length);

// 1. Ethernet Header Analysis
void analyzeEthernet(unsigned char *p) {
    cout << "\n--- ETHERNET HEADER ---\n";

    cout << "Destination MAC: ";
    for (int i = 0; i < 6; i++) {
        cout << hex << setw(2) << setfill('0')
             << (int)p[i] << (i == 5 ? "\n" : ":");
    }

    cout << "Source MAC: ";
    for (int i = 6; i < 12; i++) {
        cout << setw(2) << (int)p[i]
             << (i == 11 ? "\n" : ":");
    }

    uint16_t type = read16(p + 12);

    cout << "EtherType: 0x" << setw(4) << type << dec << "\n";
}

// 2. IP Header Analysis
void analyzeIP(unsigned char *p, int length) {
    if (length < 20) return;

    int version = p[0] >> 4;
    int headerLength = (p[0] & 0x0F) * 4;

    if (version != 4 || headerLength < 20 ||
        headerLength > length) return;

    cout << "\n--- IP HEADER ---\n";
    cout << "Version: " << version << "\n";
    cout << "Header Length: " << headerLength << " bytes\n";
    cout << "Total Length: " << read16(p + 2) << " bytes\n";
    cout << "Identification: " << read16(p + 4) << "\n";
    cout << "TTL: " << (int)p[8] << "\n";
    cout << "Protocol: " << (int)p[9] << "\n";

    cout << "Source IP: "
         << (int)p[12] << "."
         << (int)p[13] << "."
         << (int)p[14] << "."
         << (int)p[15] << "\n";

    cout << "Destination IP: "
         << (int)p[16] << "."
         << (int)p[17] << "."
         << (int)p[18] << "."
         << (int)p[19] << "\n";

    // Skip non-initial IP fragments
    uint16_t fragment = read16(p + 6);

    if ((fragment & 0x1FFF) != 0) {
        cout << "Non-initial IP fragment: transport header unavailable\n";
        return;
    }

    unsigned char *transport = p + headerLength;
    int transportLength = length - headerLength;

    if (p[9] == 6)
        analyzeTCP(transport, transportLength);
    else if (p[9] == 17)
        analyzeUDP(transport, transportLength);
    else
        cout << "Other IP protocol.\n";
}

// 3. TCP Header Analysis
void analyzeTCP(unsigned char *p, int length) {
    if (length < 20) return;

    int headerLength = (p[12] >> 4) * 4;

    if (headerLength < 20 || headerLength > length) return;

    cout << "\n--- TCP HEADER ---\n";
    cout << "Source Port: " << read16(p) << "\n";
    cout << "Destination Port: " << read16(p + 2) << "\n";
    cout << "Sequence Number: " << read32(p + 4) << "\n";
    cout << "Acknowledgment Number: " << read32(p + 8) << "\n";
    cout << "Header Length: " << headerLength << " bytes\n";

    unsigned char flags = p[13];

    cout << "Flags: "
         << ((flags & 0x02) ? "SYN " : "")
         << ((flags & 0x10) ? "ACK " : "")
         << ((flags & 0x01) ? "FIN " : "")
         << ((flags & 0x04) ? "RST " : "")
         << ((flags & 0x08) ? "PSH " : "")
         << ((flags & 0x20) ? "URG " : "") << "\n";

    cout << "Window Size: " << read16(p + 14) << "\n";
    cout << "Checksum: 0x" << hex << read16(p + 16) << dec << "\n";
}

// 4. UDP Header Analysis
void analyzeUDP(unsigned char *p, int length) {
    if (length < 8) return;

    cout << "\n--- UDP HEADER ---\n";
    cout << "Source Port: " << read16(p) << "\n";
    cout << "Destination Port: " << read16(p + 2) << "\n";
    cout << "Length: " << read16(p + 4) << " bytes\n";
    cout << "Checksum: 0x" << hex << read16(p + 6) << dec << "\n";
}

// Main Function
int main() {
    string filename;

    cout << "Enter PCAP file name: ";
    cin >> filename;

    ifstream file(filename, ios::binary);

    if (!file) {
        cout << "Cannot open file!\n";
        return 1;
    }

    PcapHeader globalHeader{};

    file.read((char*)&globalHeader, sizeof(globalHeader));

    if (!file || globalHeader.magic != 0xa1b2c3d4) {
        cout << "Invalid or unsupported PCAP file!\n";
        return 1;
    }

    if (globalHeader.network != 1) {
        cout << "Not an Ethernet capture file!\n";
        return 1;
    }

    cout << "\nPCAP file opened successfully!\n";

    int packetNumber = 0;

    while (true) {
        PacketHeader packetHeader{};

        file.read((char*)&packetHeader, sizeof(packetHeader));

        if (!file) break;

        if (packetHeader.capturedLength > 65536) {
            cout << "Invalid packet length!\n";
            break;
        }

        unsigned char *packet =
            new unsigned char[packetHeader.capturedLength];

        file.read((char*)packet, packetHeader.capturedLength);

        if (!file) {
            delete[] packet;
            break;
        }

        packetNumber++;

        cout << "\n====================================\n";
        cout << "PACKET NUMBER: " << packetNumber << "\n";
        cout << "Packet Length: "
             << packetHeader.capturedLength << " bytes\n";

        if (packetHeader.capturedLength >= 14) {
            uint16_t etherType = read16(packet + 12);

            analyzeEthernet(packet);

            if (etherType == 0x0800) {
                analyzeIP(packet + 14,
                          packetHeader.capturedLength - 14);
            } else {
                cout << "Not an IPv4 packet.\n";
            }
        }

        delete[] packet;
    }

    cout << "\nTotal Packets Analyzed: " << packetNumber << "\n";

    file.close();
    return 0;
}
