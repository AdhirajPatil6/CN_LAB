
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

const unsigned char POLY = 0x07;

// Calculate CRC-8
unsigned char calculateCRC(const string &data) {
    unsigned char crc = 0x00;

    for (unsigned char ch : data) {
        crc ^= ch;

        for (int i = 0; i < 8; i++) {
            if (crc & 0x80)
                crc = (crc << 1) ^ POLY;
            else
                crc <<= 1;
        }
    }

    return crc;
}

int main() {
    WSADATA wsa;
    SOCKET server, client;
    sockaddr_in serverAddr{};

    WSAStartup(MAKEWORD(2, 2), &wsa);

    server = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(server, 1);

    cout << "Receiver waiting for connection...\n";

    client = accept(server, NULL, NULL);

    char buffer[1024] = {0};
    int bytes = recv(client, buffer, sizeof(buffer), 0);

    if (bytes > 0) {
        string received(buffer, bytes);

        if (received.size() < 2) {
            cout << "Invalid packet received.\n";
        } else {
            string message = received.substr(0, received.size() - 1);
            unsigned char receivedCRC =
                (unsigned char)received.back();

            unsigned char calculatedCRC = calculateCRC(message);

            cout << "\nReceived message: " << message << endl;
            cout << "Received CRC: "
                 << hex << (int)receivedCRC << endl;
            cout << "Calculated CRC: "
                 << hex << (int)calculatedCRC << endl;

            if (receivedCRC == calculatedCRC) {
                cout << "\nNo error detected. Data is valid.\n";
                send(client, "ACK", 3, 0);
            } else {
                cout << "\nERROR DETECTED!\n";
                cout << "Requesting retransmission...\n";
                send(client, "NAK", 3, 0);
            }
        }
    }

    closesocket(client);
    closesocket(server);
    WSACleanup();

    return 0;
}
