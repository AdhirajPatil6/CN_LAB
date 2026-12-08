
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET server = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(54001);
    addr.sin_addr.s_addr = INADDR_ANY;

    bind(server, (sockaddr*)&addr, sizeof(addr));

    cout << "Receiver waiting for frames...\n";

    int expectedSeq = 0;
    bool droppedFirstAck = false;

    while (true) {
        char buffer[1024] = {0};
        sockaddr_in senderAddr{};
        int senderLen = sizeof(senderAddr);

        int n = recvfrom(server, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&senderAddr, &senderLen);

        if (n <= 0) continue;

        string frame(buffer, n);

        if (frame == "END") {
            cout << "Transmission completed.\n";
            break;
        }

        int seq = frame[0] - '0';
        string data = frame.substr(2);

        cout << "\nReceived frame: " << frame << endl;

        if (seq == expectedSeq) {
            cout << "Accepted data: " << data << endl;
            expectedSeq = 1 - expectedSeq;
        } else {
            cout << "Duplicate frame. Discarding data.\n";
        }

        if (seq == 0 && !droppedFirstAck) {
            cout << "Simulating lost ACK 0!\n";
            droppedFirstAck = true;
            continue;
        }

        string ack = "ACK" + to_string(seq);

        sendto(server, ack.c_str(), ack.size(), 0,
            (sockaddr*)&senderAddr, senderLen);

        cout << "Sent " << ack << endl;
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
