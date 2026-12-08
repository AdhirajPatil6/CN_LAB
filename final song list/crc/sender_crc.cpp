
#include <iostream>     // For input and output operations
#include <winsock2.h>   // For Windows socket programming
#include <string>       // For using the string datatype

using namespace std;

#pragma comment(lib, "ws2_32.lib")  // Links Winsock library in Visual Studio

const unsigned char POLY = 0x07;   // CRC-8 generator polynomial

// Function to calculate CRC-8 for the given message
unsigned char calculateCRC(const string &data) {

    unsigned char crc = 0x00;  // Initialize CRC register with 0

    // Process each character of the message one by one
    for (unsigned char ch : data) {

        crc ^= ch;  // XOR current character with CRC register

        // Process all 8 bits of the current character
        for (int i = 0; i < 8; i++) {

            // Check whether the most significant bit (MSB) is 1
            if (crc & 0x80)

                // If MSB is 1, shift left and XOR with polynomial
                crc = (crc << 1) ^ POLY;

            else

                // If MSB is 0, only shift left
                crc <<= 1;
        }
    }

    return crc;  // Return the final calculated CRC value
}

int main() {

    // Declare variables required for socket communication
    WSADATA wsa;                 // Stores Winsock information
    SOCKET client;               // Socket used by the sender
    sockaddr_in serverAddr{};    // Stores receiver IP address and port

    // Initialize Winsock version 2.2
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create an IPv4 TCP socket
    client = socket(AF_INET, SOCK_STREAM, 0);

    // Configure the receiver's address
    serverAddr.sin_family = AF_INET;                  // Use IPv4
    serverAddr.sin_port = htons(54000);               // Receiver port number
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1"); // Receiver IP (localhost)

    // Connect the sender socket to the receiver
    if (connect(client, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Connection failed!\n";

        // Close socket and release Winsock resources if connection fails
        closesocket(client);
        WSACleanup();

        return 1;  // Exit with an error
    }

    // Accept the message from the user
    string message;
    cout << "Enter message: ";
    getline(cin, message);

    // Calculate CRC before transmission
    unsigned char crc = calculateCRC(message);

    // Display generated CRC in hexadecimal format
    cout << "Generated CRC: "
         << hex << (int)crc << endl;

    // Ask whether the user wants to introduce a transmission error
    char choice;
    cout << "Introduce transmission error? (y/n): ";
    cin >> choice;

    // Introduce an error in the first character if requested
    if (choice == 'y' || choice == 'Y') {

        if (!message.empty()) {

            message[0] ^= 1;  // Flip the least significant bit of the first byte

            cout << "Error introduced in transmitted data.\n";
        }
    }

    // Create a packet containing the message and its original CRC byte
    string packet = message;

    // Append the CRC byte at the end of the message
    packet.push_back((char)crc);

    // Send the complete packet to the receiver
    send(client, packet.c_str(), packet.size(), 0);

    // Create a buffer to receive the receiver's response
    char response[10] = {0};

    // Receive ACK or NAK from the receiver
    int bytes = recv(client, response, sizeof(response), 0);

    // Display the receiver's response if data was received
    if (bytes > 0) {

        cout << "\nReceiver response: "
             << string(response, bytes) << endl;
    }

    // Close the client socket
    closesocket(client);

    // Release Winsock resources
    WSACleanup();

    return 0;  // Indicate successful program termination
}

/*
COMPILATION COMMANDS (MinGW g++):

1. Compile receiver:
   g++ receiver_crc.cpp -o receiver_crc.exe -lws2_32

2. Compile sender:
   g++ sender_crc.cpp -o sender_crc.exe -lws2_32


EXECUTION ORDER:

1. Run receiver first:
   receiver_crc.exe

2. Open another terminal and run sender:
   sender_crc.exe
*/
