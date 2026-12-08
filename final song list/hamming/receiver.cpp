//g++ receiver.cpp -o receiver.exe -lws2_32//
//.\receiver.exe//
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <sstream>
#include <vector>
using namespace std;

#pragma comment(lib, "Ws2_32.lib")

// Decode Hamming (11,7)
char decode(string s) {
    int a[12] = {0};

    for (int i = 1; i <= 11; i++)
        a[i] = s[i - 1] - '0';

    int syndrome = 0;

    // Calculate syndrome
    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;

        for (int i = 1; i <= 11; i++) {
            if (i & p)
                parity ^= a[i];
        }

        if (parity)
            syndrome += p;
    }

    cout << "\nReceived code: " << s;

    if (syndrome == 0) {
        cout << "\nNo error detected.";
    }
    else if (syndrome <= 11) {
        cout << "\nError at bit position: " << syndrome;

        // Correct the erroneous bit
        a[syndrome] ^= 1;

        cout << "\nCorrected code: ";
        for (int i = 1; i <= 11; i++)
            cout << a[i];
    }
    else {
        cout << "\nInvalid syndrome.";
        return '?';
    }

    // Extract 7 data bits
    int pos[] = {3, 5, 6, 7, 9, 10, 11};
    int ascii = 0;

    for (int i = 0; i < 7; i++)
        ascii = ascii * 2 + a[pos[i]];

    cout << "\nDecoded ASCII: " << ascii;
    cout << "\nDecoded character: " << char(ascii) << "\n";

    return char(ascii);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSocket, 1);

    cout << "Receiver waiting for connection...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed.\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Sender connected!\n";

    string received;
    char buffer[1024];
    int bytes;

    while ((bytes = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        received.append(buffer, bytes);
        if (received.find('\n') != string::npos)
            break;
    }

    cout << "\nReceived data from sender:\n";

    stringstream ss(received);
    string code;

    while (ss >> code) {
        if (code.length() == 11)
            decode(code);
        else
            cout << "Invalid codeword: " << code << "\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
