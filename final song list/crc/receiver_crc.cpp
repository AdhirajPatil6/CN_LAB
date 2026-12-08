
#include <iostream>     // For input and output: cout, cin
#include <winsock2.h>   // For Windows socket programming
#include <string>       // For using the string datatype

using namespace std;

#pragma comment(lib, "ws2_32.lib")  // Links Winsock library in Visual Studio

const unsigned char POLY = 0x07;   // CRC-8 generator polynomial

// Function to calculate CRC-8 for the received message
unsigned char calculateCRC(const string &data) {

    unsigned char crc = 0x00;  // Initialize CRC register with 0

    // Process each character of the message one by one
    for (unsigned char ch : data) {

        crc ^= ch;  // XOR the current character with CRC register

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
    SOCKET server, client;       // Server socket and client communication socket
    sockaddr_in serverAddr{};    // Stores server IP address and port number

    // Initialize Winsock version 2.2
    WSAStartup(MAKEWORD(2, 2), &wsa);

    // Create an IPv4 TCP socket
    server = socket(AF_INET, SOCK_STREAM, 0);

    // Configure server address
    serverAddr.sin_family = AF_INET;          // Use IPv4 addressing
    serverAddr.sin_port = htons(54000);       // Set port number to 54000
    serverAddr.sin_addr.s_addr = INADDR_ANY;  // Accept connections on any local interface

    // Bind the server socket to the specified IP address and port
    bind(server, (sockaddr*)&serverAddr, sizeof(serverAddr));

    // Start listening for incoming client connection requests
    // 1 represents the maximum pending connection queue size
    listen(server, 1);

    cout << "Receiver waiting for connection...\n";

    // Accept an incoming client connection
    // Returns a new socket for communication with that client
    client = accept(server, NULL, NULL);

    // Create a buffer of 1024 bytes to store received data
    char buffer[1024] = {0};

    // Receive data from the connected client
    // Returns the number of bytes received
    int bytes = recv(client, buffer, sizeof(buffer), 0);

    // Check whether data was successfully received
    if (bytes > 0) {

        // Convert received bytes into a string
        // Using bytes preserves the exact received length, including binary CRC
        string received(buffer, bytes);

        // Check whether packet contains at least one message byte and one CRC byte
        if (received.size() < 2) {

            cout << "Invalid packet received.\n";

        } else {

            // Extract the message by removing its final CRC byte
            string message = received.substr(0, received.size() - 1);

            // Extract the last byte of the packet as the received CRC
            unsigned char receivedCRC =
                (unsigned char)received.back();

            // Calculate CRC again using the received message
            unsigned char calculatedCRC = calculateCRC(message);

            // Display the received message
            cout << "\nReceived message: " << message << endl;

            // Display the CRC received from the sender in hexadecimal
            cout << "Received CRC: "
                 << hex << (int)receivedCRC << endl;

            // Display the CRC independently calculated by the receiver
            cout << "Calculated CRC: "
                 << hex << (int)calculatedCRC << endl;

            // Compare received CRC with independently calculated CRC
            if (receivedCRC == calculatedCRC) {

                // If both CRC values match, no error is detected
                cout << "\nNo error detected. Data is valid.\n";

                // Send ACK (Acknowledgement) to the sender
                send(client, "ACK", 3, 0);

            } else {

                // If CRC values differ, an error is detected
                cout << "\nERROR DETECTED!\n";
                cout << "Requesting retransmission...\n";

                // Send NAK (Negative Acknowledgement) to the sender
                send(client, "NAK", 3, 0);
            }
        }
    }

    // Close the client communication socket
    closesocket(client);

    // Close the server listening socket
    closesocket(server);

    // Release Winsock resources
    WSACleanup();

    return 0;  // Indicate successful program termination
}

// Compilation command (MinGW g++)
// g++ receiver_crc.cpp -o receiver_crc.exe -lws2_32

// Run the receiver program
// receiver_crc.exe
