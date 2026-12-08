
#include <iostream>
#include <string>
#include <thread>
#include <atomic>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

atomic<bool> running(true);
SOCKET sock;

void receiveMessages()
{
    char buffer[1024];
    sockaddr_in sender;
    int senderLen = sizeof(sender);

    while (running)
    {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(sock, &readSet);

        timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 500000;

        int ready = select(0, &readSet, NULL, NULL, &timeout);

        if (!running)
            break;

        if (ready > 0 && FD_ISSET(sock, &readSet))
        {
            int bytes = recvfrom(
                sock, buffer, sizeof(buffer) - 1, 0,
                (sockaddr*)&sender, &senderLen
            );

            if (bytes > 0)
            {
                buffer[bytes] = '\0';

                char senderIP[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &sender.sin_addr,
                          senderIP, sizeof(senderIP));

                cout << "\n[" << senderIP << "] "
                     << buffer << "\nYou: " << flush;
            }
        }
    }
}

int main()
{
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "WSAStartup failed\n";
        return 1;
    }

    sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET)
    {
        cout << "Socket creation failed\n";
        WSACleanup();
        return 1;
    }

    int localPort, peerPort;
    string peerIP;

    cout << "Enter your local port: ";
    cin >> localPort;

    cout << "Enter peer IP address: ";
    cin >> peerIP;

    cout << "Enter peer port: ";
    cin >> peerPort;

    sockaddr_in localAddr{};
    localAddr.sin_family = AF_INET;
    localAddr.sin_port = htons(localPort);
    localAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&localAddr,
             sizeof(localAddr)) == SOCKET_ERROR)
    {
        cout << "Bind failed. Port may already be in use.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    sockaddr_in peerAddr{};
    peerAddr.sin_family = AF_INET;
    peerAddr.sin_port = htons(peerPort);

    if (inet_pton(AF_INET, peerIP.c_str(),
                  &peerAddr.sin_addr) != 1)
    {
        cout << "Invalid peer IP address\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "\nUDP Chat started!\n";
    cout << "Type exit to quit.\n\n";

    thread receiver(receiveMessages);

    string message;

    while (running)
    {
        cout << "You: ";
        if (!getline(cin, message))
            break;

        if (message == "exit")
            break;

        if (!message.empty())
        {
            sendto(sock, message.c_str(),
                   (int)message.length(), 0,
                   (sockaddr*)&peerAddr,
                   sizeof(peerAddr));
        }
    }

    running = false;
    receiver.join();

    closesocket(sock);
    WSACleanup();

    cout << "\nChat ended.\n";
    return 0;
}
///g++ udp.cpp -o udp.exe -lws2_32 -std=c++17  .\udp_chat.exeEnter your local port: 55001Enter peer IP address: 127.0.0.1Enter peer port: 55002///
