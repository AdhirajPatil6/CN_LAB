
#include <iostream>
#include <winsock2.h>
#include <string>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET client = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(54001);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Set ACK timeout to 2 seconds
    DWORD timeout = 2000;
    setsockopt(client, SOL_SOCKET, SO_RCVTIMEO,
        (char*)&timeout, sizeof(timeout));

    int seq = 0;
    string data;

    cout << "Enter number of frames: ";
    int count;
    cin >> count;
    cin.ignore();

    for (int i = 0; i < count; i++) {
        cout << "Enter data for frame " << i + 1 << ": ";
        getline(cin, data);

        string frame = to_string(seq) + "|" + data;

        while (true) {
            cout << "\nSending frame: " << frame << endl;

            sendto(client, frame.c_str(), frame.size(), 0,
                (sockaddr*)&receiver, sizeof(receiver));

            char buffer[100] = {0};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int n = recvfrom(client, buffer, sizeof(buffer) - 1, 0,
                (sockaddr*)&from, &fromLen);

            if (n > 0) {
                string ack(buffer, n);

                if (ack == "ACK" + to_string(seq)) {
                    cout << "Received " << ack << endl;
                    cout << "Frame successfully acknowledged.\n";
                    break;
                }
            }

            cout << "Timeout! Retransmitting frame...\n";
        }

        seq = 1 - seq;
    }

    string endMsg = "END";
    sendto(client, endMsg.c_str(), endMsg.size(), 0,
        (sockaddr*)&receiver, sizeof(receiver));

    closesocket(client);
    WSACleanup();

    return 0;
}
///g++ receiver.cpp -o receiver.exe -lws2_32//
//g++ sender.cpp -o sender.exe -lws2_32//
///udp.port == 54001///