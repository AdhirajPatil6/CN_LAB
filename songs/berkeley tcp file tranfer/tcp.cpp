
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <fstream>
#include <string>
#include <cstring>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 8080;

// Send all bytes, even if send() sends partially
bool sendAll(SOCKET s, const char* data, int len) {
    int total = 0;

    while (total < len) {
        int n = send(s, data + total, len - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }
    return true;
}

// Receive an exact number of bytes
bool recvExact(SOCKET s, char* data, int len) {
    int total = 0;

    while (total < len) {
        int n = recv(s, data + total, len - total, 0);

        if (n <= 0)
            return false;

        total += n;
    }
    return true;
}

// Send a line ending with newline
bool sendLine(SOCKET s, const string& msg) {
    string data = msg + "\n";
    return sendAll(s, data.c_str(), (int)data.size());
}

// Receive one line
bool recvLine(SOCKET s, string& msg) {
    msg.clear();
    char ch;

    while (true) {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0)
            return false;

        if (ch == '\n')
            return true;

        msg += ch;

        if (msg.size() > 1024)
            return false;
    }
}

// SERVER MODE
void serverMode() {

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr,
         sizeof(serverAddr));

    listen(serverSocket, 1);

    cout << "Server waiting for connection...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        return;
    }

    cout << "Client connected!\n";

    // Receive Hello
    string message;
    recvLine(clientSocket, message);

    cout << "Client says: " << message << endl;

    // Reply Hello
    sendLine(clientSocket, "Hello from Server!");

    // Receive file information
    string header;
    if (!recvLine(clientSocket, header)) {
        cout << "File header not received\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    if (header.rfind("FILE ", 0) != 0) {
        cout << "Invalid file header\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    long long fileSize = stoll(header.substr(5));

    if (fileSize < 0 || fileSize > 1000000000LL) {
        cout << "Invalid file size\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    ofstream file("received_file.bin", ios::binary);

    char buffer[4096];
    long long received = 0;

    while (received < fileSize) {

        int chunk = (int)min(4096LL, fileSize - received);

        if (!recvExact(clientSocket, buffer, chunk)) {
            cout << "File transfer failed\n";
            break;
        }

        file.write(buffer, chunk);
        received += chunk;
    }

    file.close();

    if (received == fileSize)
        cout << "File received successfully!\n";

    cout << "Saved as received_file.bin\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
}

// CLIENT MODE
void clientMode() {

    string ip;

    cout << "Enter Server IP Address: ";
    cin >> ip;

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);

    inet_pton(AF_INET, ip.c_str(), &serverAddr.sin_addr);

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        return;
    }

    cout << "Connected to Server!\n";

    // Send Hello
    sendLine(clientSocket, "Hello from Client!");

    // Receive reply
    string reply;
    recvLine(clientSocket, reply);

    cout << "Server says: " << reply << endl;

    // Select file
    string filename;

    cout << "Enter file path to send: ";
    cin >> ws;
    getline(cin, filename);

    ifstream file(filename, ios::binary | ios::ate);

    if (!file) {
        cout << "Cannot open file!\n";
        closesocket(clientSocket);
        return;
    }

    long long fileSize = file.tellg();
    file.seekg(0, ios::beg);

    // Send file size first
    string header = "FILE " + to_string(fileSize);

    if (!sendLine(clientSocket, header)) {
        cout << "Header sending failed\n";
        file.close();
        closesocket(clientSocket);
        return;
    }

    // Send file data
    char buffer[4096];
    long long sent = 0;

    while (file.read(buffer, sizeof(buffer)) || file.gcount() > 0) {

        int bytes = (int)file.gcount();

        if (!sendAll(clientSocket, buffer, bytes)) {
            cout << "File sending failed\n";
            break;
        }

        sent += bytes;
    }

    file.close();

    if (sent == fileSize)
        cout << "File sent successfully!\n";

    closesocket(clientSocket);
}

int main() {

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    int choice;

    cout << "\n1. Server Mode\n";
    cout << "2. Client Mode\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice == 1)
        serverMode();
    else if (choice == 2)
        clientMode();
    else
        cout << "Invalid choice\n";

    WSACleanup();

    return 0;
}
//g++ tcp.cpp -o tcp.exe -lws2_32//
//tcp.port==8080//
