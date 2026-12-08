
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// Receive messages from server
void receiveMessages(SOCKET clientSocket) {
    char buffer[1024];

    while (true) {
        int bytes = recv(
            clientSocket, buffer,
            sizeof(buffer), 0
        );

        if (bytes <= 0) {
            cout << "\nDisconnected from server.\n";
            break;
        }

        cout << "\n" << string(buffer, bytes) << endl;
        cout << "You: " << flush;
    }
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!\n";
        return 1;
    }

    SOCKET clientSocket = socket(
        AF_INET, SOCK_STREAM, IPPROTO_TCP
    );

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(54002);
    serverAddress.sin_addr.s_addr =
        inet_addr("127.0.0.1");

    if (connect(clientSocket,
                (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Connection failed!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to chat server!\n";
    cout << "Type exit to leave the chat.\n";

    thread receiver(
        receiveMessages, clientSocket
    );

    string message;

    while (true) {
        cout << "You: ";
        getline(cin, message);

        if (message == "exit")
            break;

        if (message.empty())
            continue;

        int sent = send(
            clientSocket, message.c_str(),
            (int)message.size(), 0
        );

        if (sent == SOCKET_ERROR) {
            cout << "Message sending failed.\n";
            break;
        }
    }

    shutdown(clientSocket, SD_BOTH);
    closesocket(clientSocket);

    receiver.join();

    WSACleanup();

    return 0;
}
//g++ server.cpp -o server.exe -lws2_32 -std=c++17//
//g++ client.cpp -o client.exe -lws2_32 -std=c++17//