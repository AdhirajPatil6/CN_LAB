
#include <iostream>
#include <string>
#include <sstream>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

const int SENDER_PORT = 55011;
const int RECEIVER_PORT = 55012;
const int TOTAL_PACKETS = 10;
const int WINDOW_SIZE = 4;
const int TIMEOUT_SECONDS = 2;

void sender() {
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in local{}, receiver{};
    local.sin_family = AF_INET;
    local.sin_port = htons(SENDER_PORT);
    local.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr*)&local, sizeof(local));

    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(RECEIVER_PORT);
    inet_pton(AF_INET, "127.0.0.1", &receiver.sin_addr);

    bool acknowledged[TOTAL_PACKETS] = {false};
    int base = 0;
    int nextSeq = 0;

    cout << "\n--- SELECTIVE REPEAT SENDER STARTED ---\n";

    while (base < TOTAL_PACKETS) {

        // Send packets within the window
        while (nextSeq < base + WINDOW_SIZE &&
               nextSeq < TOTAL_PACKETS) {

            string packet = "DATA " + to_string(nextSeq) +
                            " Packet_" + to_string(nextSeq);

            sendto(sock, packet.c_str(), (int)packet.size(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            cout << "Sent Packet " << nextSeq << endl;
            nextSeq++;
        }

        // Wait for ACK
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);

        timeval timeout{};
        timeout.tv_sec = TIMEOUT_SECONDS;

        int result = select(0, &readSet, NULL, NULL, &timeout);

        if (result > 0) {
            char buffer[1024] = {};
            sockaddr_in from{};
            int fromLen = sizeof(from);

            int bytes = recvfrom(sock, buffer, sizeof(buffer) - 1,
                                 0, (sockaddr*)&from, &fromLen);

            if (bytes > 0) {
                buffer[bytes] = '\0';

                string type;
                int ack;

                istringstream input(buffer);
                input >> type >> ack;

                if (type == "ACK" &&
                    ack >= base && ack < nextSeq &&
                    ack < TOTAL_PACKETS) {

                    if (!acknowledged[ack]) {
                        acknowledged[ack] = true;
                        cout << "Received ACK " << ack << endl;
                    }
                }
            }
        }
        else {
            // Retransmit only unacknowledged packets
            cout << "\nTIMEOUT! Checking unacknowledged packets...\n";

            for (int i = base; i < nextSeq; i++) {
                if (!acknowledged[i]) {
                    string packet = "DATA " + to_string(i) +
                                    " Packet_" + to_string(i);

                    sendto(sock, packet.c_str(), (int)packet.size(), 0,
                           (sockaddr*)&receiver, sizeof(receiver));

                    cout << "Retransmitting Packet " << i << endl;
                }
            }
        }

        // Slide window over consecutively acknowledged packets
        while (base < TOTAL_PACKETS && acknowledged[base]) {
            base++;
        }
    }

    cout << "\nAll packets acknowledged successfully!\n";
    closesocket(sock);
}

void receiver() {
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    sockaddr_in local{};
    local.sin_family = AF_INET;
    local.sin_port = htons(RECEIVER_PORT);
    local.sin_addr.s_addr = INADDR_ANY;

    bind(sock, (sockaddr*)&local, sizeof(local));

    bool received[TOTAL_PACKETS] = {false};
    int expected = 0;
    bool dropped = false;

    cout << "\n--- SELECTIVE REPEAT RECEIVER STARTED ---\n";

    while (expected < TOTAL_PACKETS) {

        char buffer[1024] = {};
        sockaddr_in senderAddress{};
        int senderLen = sizeof(senderAddress);

        int bytes = recvfrom(sock, buffer, sizeof(buffer) - 1,
                             0, (sockaddr*)&senderAddress, &senderLen);

        if (bytes <= 0)
            continue;

        buffer[bytes] = '\0';

        string type, payload;
        int seq;

        istringstream input(buffer);
        input >> type >> seq >> payload;

        if (type != "DATA" || seq < 0 || seq >= TOTAL_PACKETS)
            continue;

        cout << "\nReceived Packet " << seq << endl;

        // Simulate loss of Packet 2 once
        if (seq == 2 && !dropped) {
            cout << "Packet 2 intentionally dropped!\n";
            dropped = true;
            continue;
        }

        // Accept packets within the receiver window
        if (seq >= expected && seq < expected + WINDOW_SIZE) {
            if (!received[seq]) {
                received[seq] = true;
                cout << "Packet " << seq << " accepted and buffered.\n";
            }
            else {
                cout << "Duplicate Packet " << seq << " received.\n";
            }
        }
        else if (seq < expected && received[seq]) {
            cout << "Duplicate Packet " << seq << " received.\n";
        }
        else {
            cout << "Packet outside receiver window discarded.\n";
            continue;
        }

        // Send individual ACK
        string response = "ACK " + to_string(seq);

        sendto(sock, response.c_str(), (int)response.size(), 0,
               (sockaddr*)&senderAddress, senderLen);

        cout << "Sent ACK " << seq << endl;

        // Advance receiver window when consecutive packets arrive
        while (expected < TOTAL_PACKETS && received[expected]) {
            cout << "Packet " << expected
                 << " delivered in order.\n";
            expected++;
        }
    }

    cout << "\nAll packets received successfully!\n";
    closesocket(sock);
}

int main(int argc, char* argv[]) {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    if (argc < 2) {
        cout << "Usage:\n";
        cout << "selective_repeat.exe sender\n";
        cout << "selective_repeat.exe receiver\n";
    }
    else if (string(argv[1]) == "sender") {
        sender();
    }
    else if (string(argv[1]) == "receiver") {
        receiver();
    }
    else {
        cout << "Invalid mode. Use sender or receiver.\n";
    }

    WSACleanup();
    return 0;
}
//g++ selective_repeat.cpp -o selective_repeat.exe -lws2_32 -std=c++17//
//udp.port == 55011 || udp.port == 55012//