
#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <cstdint>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 8080;
const int CHUNK_SIZE = 1024;
const uint32_t MAGIC = 0x12345678;
const int MAX_RETRIES = 10;

#pragma pack(push, 1)
struct Packet {
    uint32_t magic;
    uint32_t seq;
    uint16_t len;
    uint8_t type;
};
#pragma pack(pop)

// Packet types:
// 0 = File metadata
// 1 = File data
// 2 = End of file
// 3 = Acknowledgement

void sendPacket(SOCKET s, sockaddr_in &addr,
                uint8_t type, uint32_t seq,
                const char *data, uint16_t len) {

    Packet p;
    p.magic = htonl(MAGIC);
    p.seq = htonl(seq);
    p.len = htons(len);
    p.type = type;

    char buffer[sizeof(Packet) + CHUNK_SIZE];

    memcpy(buffer, &p, sizeof(Packet));

    if (len > 0)
        memcpy(buffer + sizeof(Packet), data, len);

    sendto(s, buffer, sizeof(Packet) + len, 0,
           (sockaddr*)&addr, sizeof(addr));
}

bool waitForAck(SOCKET s, uint32_t expectedSeq) {
    char buffer[sizeof(Packet) + CHUNK_SIZE];
    sockaddr_in from;
    int fromLen = sizeof(from);

    int n = recvfrom(s, buffer, sizeof(buffer), 0,
                     (sockaddr*)&from, &fromLen);

    if (n < (int)sizeof(Packet))
        return false;

    Packet ack;
    memcpy(&ack, buffer, sizeof(Packet));

    return ntohl(ack.magic) == MAGIC &&
           ack.type == 3 &&
           ntohl(ack.seq) == expectedSeq;
}

bool sendReliable(SOCKET s, sockaddr_in &receiver,
                  uint8_t type, uint32_t seq,
                  const char *data, uint16_t len) {

    for (int attempt = 1; attempt <= MAX_RETRIES; attempt++) {
        sendPacket(s, receiver, type, seq, data, len);

        if (waitForAck(s, seq))
            return true;

        cout << "No ACK. Retrying packet "
             << seq << " (attempt " << attempt << ")\n";
    }

    return false;
}

void receiverMode() {
    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    if (s == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        return;
    }

    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(PORT);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(s, (sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        cout << "Bind failed.\n";
        closesocket(s);
        return;
    }

    cout << "UDP Receiver waiting on port " << PORT << "...\n";

    char buffer[sizeof(Packet) + CHUNK_SIZE];
    sockaddr_in client{};
    int clientLen = sizeof(client);

    string filename;
    ofstream output;
    uint32_t expectedSeq = 1;
    uint64_t expectedSize = 0;
    uint64_t receivedSize = 0;
    bool metadataReceived = false;

    while (true) {
        int n = recvfrom(s, buffer, sizeof(buffer), 0,
                         (sockaddr*)&client, &clientLen);

        if (n < (int)sizeof(Packet))
            continue;

        Packet p;
        memcpy(&p, buffer, sizeof(Packet));

        uint32_t magic = ntohl(p.magic);
        uint32_t seq = ntohl(p.seq);
        uint16_t len = ntohs(p.len);
        uint8_t type = p.type;

        if (magic != MAGIC ||
            len > CHUNK_SIZE ||
            n != (int)(sizeof(Packet) + len))
            continue;

        char *payload = buffer + sizeof(Packet);

        if (type == 0 && seq == 0) {
            // Metadata: category|filename|file size
            string meta(payload, len);

            size_t a = meta.find('|');
            size_t b = meta.find('|', a + 1);

            if (a == string::npos || b == string::npos)
                continue;

            string category = meta.substr(0, a);
            filename = meta.substr(a + 1, b - a - 1);

            try {
                expectedSize = stoull(meta.substr(b + 1));
            } catch (...) {
                continue;
            }

            // Basic filename validation
            if (filename.empty() ||
                filename == "." || filename == ".." ||
                filename.find('/') != string::npos ||
                filename.find('\\') != string::npos ||
                filename.find('|') != string::npos ||
                filename.find('\n') != string::npos ||
                expectedSize > 2000000000ULL) {
                cout << "Invalid file information.\n";
                continue;
            }

            output.close();
            output.open("received_" + filename,
                        ios::binary | ios::out);

            if (!output) {
                cout << "Cannot create output file.\n";
                continue;
            }

            expectedSeq = 1;
            receivedSize = 0;
            metadataReceived = true;

            cout << "\nReceiving " << category
                 << " file: " << filename << "\n";

            sendPacket(s, client, 3, 0, nullptr, 0);
        }
        else if (type == 1 && metadataReceived) {
            if (seq == expectedSeq) {
                if (receivedSize + len > expectedSize)
                    continue;

                output.write(payload, len);
                receivedSize += len;
                expectedSeq++;
            }

            // ACK the last correctly received sequence.
            sendPacket(s, client, 3, expectedSeq - 1,
                       nullptr, 0);
        }
        else if (type == 2 && metadataReceived) {
            if (seq == expectedSeq &&
                receivedSize == expectedSize) {

                output.close();

                sendPacket(s, client, 3, seq, nullptr, 0);

                cout << "File received successfully!\n";
                cout << "Saved as: received_" << filename << "\n";

                metadataReceived = false;
                break;
            }

            sendPacket(s, client, 3, expectedSeq - 1,
                       nullptr, 0);
        }
    }

    closesocket(s);
}

void senderMode() {
    string ip, path, category;

    cout << "Enter receiver IP address: ";
    cin >> ip;

    cout << "\nChoose file type:\n";
    cout << "1. Script\n2. Text\n3. Audio\n4. Video\n";
    cout << "Enter choice: ";

    int choice;
    cin >> choice;

    switch (choice) {
        case 1: category = "SCRIPT"; break;
        case 2: category = "TEXT";  break;
        case 3: category = "AUDIO"; break;
        case 4: category = "VIDEO"; break;
        default:
            cout << "Invalid choice.\n";
            return;
    }

    cout << "Enter complete file path: ";
    cin.ignore();
    getline(cin, path);

    ifstream file(path, ios::binary | ios::ate);

    if (!file) {
        cout << "Cannot open file.\n";
        return;
    }

    uint64_t fileSize =
        static_cast<uint64_t>(file.tellg());

    if (fileSize > 2000000000ULL) {
        cout << "File is too large for this demo.\n";
        return;
    }

    file.seekg(0, ios::beg);

    size_t slash = path.find_last_of("\\/");
    string filename =
        (slash == string::npos) ? path : path.substr(slash + 1);

    if (filename.empty() || filename.find('|') != string::npos ||
        filename.find('\n') != string::npos) {
        cout << "Invalid filename.\n";
        return;
    }

    SOCKET s = socket(AF_INET, SOCK_DGRAM, 0);

    if (s == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        return;
    }

    // Set ACK timeout to 1 second.
    DWORD timeout = 1000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO,
               (char*)&timeout, sizeof(timeout));

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);

    if (inet_pton(AF_INET, ip.c_str(),
                  &receiver.sin_addr) != 1) {
        cout << "Invalid IP address.\n";
        closesocket(s);
        return;
    }

    // Send file metadata.
    string metadata = category + "|" + filename +
                      "|" + to_string(fileSize);

    if (metadata.size() > CHUNK_SIZE ||
        !sendReliable(s, receiver, 0, 0,
                      metadata.c_str(),
                      (uint16_t)metadata.size())) {
        cout << "Metadata transfer failed.\n";
        closesocket(s);
        return;
    }

    char data[CHUNK_SIZE];
    uint32_t seq = 1;
    uint64_t totalSent = 0;

    while (file.read(data, CHUNK_SIZE) || file.gcount() > 0) {
        uint16_t bytes =
            static_cast<uint16_t>(file.gcount());

        if (!sendReliable(s, receiver, 1, seq,
                          data, bytes)) {
            cout << "File transfer failed.\n";
            closesocket(s);
            return;
        }

        totalSent += bytes;
        seq++;
    }

    // Send end-of-file packet.
    if (sendReliable(s, receiver, 2, seq, nullptr, 0)) {
        cout << "\nFile sent successfully!\n";
        cout << "Total bytes sent: " << totalSent << "\n";
    } else {
        cout << "Final confirmation not received.\n";
    }

    file.close();
    closesocket(s);
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    cout << "===== UDP FILE TRANSFER =====\n";
    cout << "1. Receiver Mode\n";
    cout << "2. Sender Mode\n";
    cout << "Enter choice: ";

    int choice;
    cin >> choice;

    if (choice == 1)
        receiverMode();
    else if (choice == 2)
        senderMode();
    else
        cout << "Invalid choice.\n";

    WSACleanup();
    return 0;
}
//g++ udp_file_transfer.cpp -o udp_file_transfer.exe -lws2_32//
//ip and the n server//