
#include <iostream>
#include <winsock2.h>
#include <thread>
#include <vector>
#include <mutex>
#include <algorithm>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

vector<SOCKET> clients;
mutex clientsMutex;

// Send message to all connected clients
void broadcastMessage(string message, SOCKET sender) {
    lock_guard<mutex> lock(clientsMutex);

    for (SOCKET client : clients) {
        if (client != sender) {
            send(client, message.c_str(),
                 (int)message.size(), 0);
        }
    }
}

// Handle individual client
void handleClient(SOCKET client) {
    char buffer[1024];

    while (true) {
        int bytes = recv(client, buffer,
                         sizeof(buffer), 0);

        if (bytes <= 0)
            break;

        string message(buffer, bytes);

        cout << "Received: " << message << endl;

        broadcastMessage(message, client);
    }

    {
        lock_guard<mutex> lock(clientsMutex);

        clients.erase(
            remove(clients.begin(), clients.end(), client),
            clients.end()
        );
    }

    cout << "Client disconnected.\n";
    shutdown(client, SD_BOTH);
    closesocket(client);
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!\n";
        return 1;
    }

    SOCKET serverSocket = socket(
        AF_INET, SOCK_STREAM, IPPROTO_TCP
    );

    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(54002);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket,
             (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (listen(serverSocket, SOMAXCONN) == SOCKET_ERROR) {
        cout << "Listen failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Chat server started on port 54002...\n";
    cout << "Waiting for clients...\n";

    while (true) {
        SOCKET clientSocket = accept(
            serverSocket, nullptr, nullptr
        );

        if (clientSocket == INVALID_SOCKET) {
            cout << "Client connection failed.\n";
            continue;
        }

        {
            lock_guard<mutex> lock(clientsMutex);
            clients.push_back(clientSocket);
        }

        cout << "New client connected!\n";

        thread clientThread(
            handleClient, clientSocket
        );

        clientThread.detach();
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
