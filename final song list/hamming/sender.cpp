//g++ sender.cpp -o sender.exe -lws2_32//
//.\sender.exe//
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
using namespace std;

#pragma comment(lib, "Ws2_32.lib")

// Encode 7-bit ASCII using Hamming (11,7)
string encode(char ch) {
    int a[12] = {0};

    int pos[] = {3, 5, 6, 7, 9, 10, 11};

    int value = (unsigned char)ch;

    // Insert 7 data bits
    for (int i = 0; i < 7; i++)
        a[pos[i]] = (value >> (6 - i)) & 1;

    // Generate even parity bits
    for (int p = 1; p <= 8; p *= 2) {
        int parity = 0;

        for (int i = 1; i <= 11; i++) {
            if ((i & p) && i != p)
                parity ^= a[i];
        }

        a[p] = parity;
    }

    string result = "";

    for (int i = 1; i <= 11; i++)
        result += char('0' + a[i]);

    return result;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    string serverIP;

    cout << "Enter receiver IP address: ";
    cin >> serverIP;

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(54000);
    if (InetPtonA(AF_INET, serverIP.c_str(),
              &serverAddr.sin_addr) != 1) {
        cout << "Invalid IP address.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed. Check IP and server.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to receiver!\n";

    cin.ignore();

    string message;
    cout << "Enter message: ";
    getline(cin, message);

    string packet = "";

    cout << "\nGenerated Hamming codes:\n";

    for (char ch : message) {
        if ((unsigned char)ch > 127) {
            cout << "Only 7-bit ASCII characters are supported.\n";
            closesocket(clientSocket);
            WSACleanup();
            return 1;
        }

        string code = encode(ch);
        cout << ch << " -> " << code << "\n";
        packet += code + " ";
    }

    // Optional intentional error for demonstration
    char choice;
    cout << "\nIntroduce a single-bit error? (y/n): ";
    cin >> choice;

    if ((choice == 'y' || choice == 'Y') && !message.empty()) {
        int bit;
        cout << "Enter bit position to flip (1-11): ";
        cin >> bit;

        if (bit >= 1 && bit <= 11) {
            // Flip a bit in the first codeword
            packet[bit - 1] =
                (packet[bit - 1] == '0') ? '1' : '0';

            cout << "Error introduced at bit " << bit << ".\n";
        }
        else {
            cout << "Invalid position. No error introduced.\n";
        }
    }

    packet += "\n";

    int sent = send(clientSocket, packet.c_str(),
                    (int)packet.length(), 0);

    if (sent == SOCKET_ERROR)
        cout << "Transmission failed.\n";
    else
        cout << "\nData transmitted successfully!\n";

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
