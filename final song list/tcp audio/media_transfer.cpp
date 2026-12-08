
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <fstream>
#include <string>
#include <algorithm>
#include <sstream>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 8080;
const int BUFFER_SIZE = 4096;

// Send all bytes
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

// Receive exact number of bytes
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

// Send newline-terminated message
bool sendLine(SOCKET s, const string& msg) {
    string data = msg + "\n";
    return sendAll(s, data.c_str(), (int)data.size());
}

// Receive newline-terminated message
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

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        return;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed\n";
        closesocket(serverSocket);
        return;
    }

    listen(serverSocket, 1);

    cout << "Server waiting for connection...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        return;
    }

    cout << "Client connected!\n";

    string type, filename, sizeText;

    // Receive file details
    if (!recvLine(clientSocket, type) ||
        !recvLine(clientSocket, filename) ||
        !recvLine(clientSocket, sizeText)) {

        cout << "File information not received\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    // Validate file type
    if (type != "AUDIO" && type != "VIDEO") {
        cout << "Invalid file type\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    // Prevent directory traversal
    if (filename.empty() ||
        filename.find_first_of("/\\:") != string::npos ||
        filename == "." || filename == "..") {

        cout << "Invalid filename\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    long long fileSize;

    try {
        size_t pos;
        fileSize = stoll(sizeText, &pos);

        if (pos != sizeText.size() ||
            fileSize < 0 || fileSize > 2000000000LL)
            throw invalid_argument("Invalid size");

    } catch (...) {
        cout << "Invalid file size\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    string outputName = "received_" + filename;

    ofstream file(outputName, ios::binary);

    if (!file) {
        cout << "Cannot create output file\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        return;
    }

    cout << "\nReceiving " << type << " file: "
         << filename << endl;

    cout << "File size: " << fileSize << " bytes\n";

    sendLine(clientSocket, "READY");

    char buffer[BUFFER_SIZE];
    long long received = 0;
    bool success = true;

    while (received < fileSize) {

        int chunk = (int)min(
            (long long)BUFFER_SIZE,
            fileSize - received
        );

        if (!recvExact(clientSocket, buffer, chunk)) {
            success = false;
            break;
        }

        file.write(buffer, chunk);

        if (!file) {
            success = false;
            break;
        }

        received += chunk;
    }

    file.close();

    if (success && received == fileSize) {
        cout << "\nFile received successfully!\n";
        cout << "Saved as: " << outputName << endl;
        sendLine(clientSocket, "TRANSFER COMPLETE");
    }
    else {
        cout << "File transfer failed\n";
        sendLine(clientSocket, "TRANSFER FAILED");
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
}

// CLIENT MODE
void clientMode() {

    string ip;

    cout << "Enter Server IP Address: ";
    cin >> ip;

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed\n";
        return;
    }

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, ip.c_str(),
                  &serverAddr.sin_addr) != 1) {
        cout << "Invalid IP address\n";
        closesocket(clientSocket);
        return;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Connection failed\n";
        closesocket(clientSocket);
        return;
    }

    cout << "Connected to server!\n";

    int choice;

    cout << "\n1. Audio File Transfer\n";
    cout << "2. Video File Transfer\n";
    cout << "Enter choice: ";
    cin >> choice;

    if (choice != 1 && choice != 2) {
        cout << "Invalid choice\n";
        closesocket(clientSocket);
        return;
    }

    string type = (choice == 1) ? "AUDIO" : "VIDEO";

    string path;

    cout << "Enter file path: ";
    cin.ignore();
    getline(cin, path);

    // Extract filename from path
    size_t pos = path.find_last_of("\\/");
    string filename = (pos == string::npos)
                    ? path : path.substr(pos + 1);

    if (filename.empty() ||
        filename.find_first_of("\r\n") != string::npos) {
        cout << "Invalid filename\n";
        closesocket(clientSocket);
        return;
    }

    ifstream file(path, ios::binary | ios::ate);

    if (!file) {
        cout << "Cannot open file!\n";
        closesocket(clientSocket);
        return;
    }

    long long fileSize = file.tellg();

    if (fileSize < 0 || fileSize > 2000000000LL) {
        cout << "Invalid file size\n";
        file.close();
        closesocket(clientSocket);
        return;
    }

    file.seekg(0, ios::beg);

    // Send file information
    if (!sendLine(clientSocket, type) ||
        !sendLine(clientSocket, filename) ||
        !sendLine(clientSocket, to_string(fileSize))) {

        cout << "Sending file information failed\n";
        file.close();
        closesocket(clientSocket);
        return;
    }

    string response;

    if (!recvLine(clientSocket, response) ||
        response != "READY") {

        cout << "Server is not ready\n";
        file.close();
        closesocket(clientSocket);
        return;
    }

    cout << "\nSending " << type << " file...\n";

    char buffer[BUFFER_SIZE];
    long long sent = 0;
    bool success = true;

    while (file.read(buffer, BUFFER_SIZE) ||
           file.gcount() > 0) {

        int bytes = (int)file.gcount();

        if (!sendAll(clientSocket, buffer, bytes)) {
            success = false;
            break;
        }

        sent += bytes;
    }

    file.close();

    if (success && sent == fileSize) {

        if (recvLine(clientSocket, response))
            cout << response << endl;
        else
            cout << "Server disconnected before confirmation\n";
    }
    else {
        cout << "File sending failed\n";
    }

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
//g++ media_transfer.cpp -o media_transfer.exe -lws2_32//
//tcp.port==8080//