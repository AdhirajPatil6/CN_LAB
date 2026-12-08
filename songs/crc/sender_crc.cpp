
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
    SOCKET client;
    sockaddr_in serverAddr{};

    WSAStartup(MAKEWORD(2, 2), &wsa);

    client = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(client, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed!\n";
        closesocket(client);
        WSACleanup();
        return 1;
    }

    string message;
    cout << "Enter message: ";
    getline(cin, message);

    unsigned char crc = calculateCRC(message);

    cout << "Generated CRC: "
         << hex << (int)crc << endl;

    char choice;
    cout << "Introduce transmission error? (y/n): ";
    cin >> choice;

    if (choice == 'y' || choice == 'Y') {
        if (!message.empty()) {
            message[0] ^= 1;
            cout << "Error introduced in transmitted data.\n";
        }
    }

    // Send message followed by its original CRC byte
    string packet = message;
    packet.push_back((char)crc);

    send(client, packet.c_str(), packet.size(), 0);

    char response[10] = {0};
    int bytes = recv(client, response, sizeof(response), 0);

    if (bytes > 0) {
        cout << "\nReceiver response: "
             << string(response, bytes) << endl;
    }

    closesocket(client);
    WSACleanup();

    return 0;
}
//g++ receiver_crc.cpp -o receiver_crc.exe -lws2_32//
//g++ sender_crc.cpp -o sender_crc.exe -lws2_32//