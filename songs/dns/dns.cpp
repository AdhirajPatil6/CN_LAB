
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
using namespace std;

// 1. Forward DNS Lookup: Hostname to IP
void forwardLookup() {
    string hostname;

    cout << "Enter hostname (e.g. google.com): ";
    cin >> hostname;

    addrinfo hints{}, *result = nullptr;

    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int status = getaddrinfo(
        hostname.c_str(), nullptr, &hints, &result
    );

    if (status != 0) {
        cout << "DNS lookup failed: "
             << gai_strerrorA(status) << endl;
        return;
    }

    cout << "\nIP Addresses:\n";

    for (addrinfo *p = result; p != nullptr; p = p->ai_next) {
        char ip[INET6_ADDRSTRLEN];

        void *address;

        if (p->ai_family == AF_INET) {
            sockaddr_in *ipv4 =
                (sockaddr_in *)p->ai_addr;
            address = &(ipv4->sin_addr);
        }
        else if (p->ai_family == AF_INET6) {
            sockaddr_in6 *ipv6 =
                (sockaddr_in6 *)p->ai_addr;
            address = &(ipv6->sin6_addr);
        }
        else {
            continue;
        }

        inet_ntop(p->ai_family, address, ip, sizeof(ip));

        cout << ip << endl;
    }

    freeaddrinfo(result);
}

// 2. Reverse DNS Lookup: IP to Hostname
void reverseLookup() {
    string ip;

    cout << "Enter IP address: ";
    cin >> ip;

    sockaddr_storage address{};
    int addressLength;

    // Check IPv4
    sockaddr_in *ipv4 =
        (sockaddr_in *)&address;

    if (InetPtonA(AF_INET, ip.c_str(),
                  &(ipv4->sin_addr)) == 1) {
        ipv4->sin_family = AF_INET;
        addressLength = sizeof(sockaddr_in);
    }
    // Check IPv6
    else {
        sockaddr_in6 *ipv6 =
            (sockaddr_in6 *)&address;

        if (InetPtonA(AF_INET6, ip.c_str(),
                      &(ipv6->sin6_addr)) != 1) {
            cout << "Invalid IP address!\n";
            return;
        }

        ipv6->sin6_family = AF_INET6;
        addressLength = sizeof(sockaddr_in6);
    }

    char hostname[NI_MAXHOST];

    int status = getnameinfo(
        (sockaddr *)&address,
        addressLength,
        hostname,
        sizeof(hostname),
        nullptr,
        0,
        NI_NAMEREQD
    );

    if (status != 0) {
        cout << "Reverse DNS lookup failed.\n";
        cout << "No hostname record found for this IP.\n";
    }
    else {
        cout << "\nHostname: " << hostname << endl;
    }
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed!\n";
        return 1;
    }

    int choice;

    do {
        cout << "\n===== DNS LOOKUP PROGRAM =====\n";
        cout << "1. Hostname to IP Address\n";
        cout << "2. IP Address to Hostname\n";
        cout << "0. Exit\n";

        cout << "Enter your choice: ";
        cin >> choice;

        switch (choice) {
            case 1:
                forwardLookup();
                break;

            case 2:
                reverseLookup();
                break;

            case 0:
                cout << "Exiting DNS Lookup...\n";
                break;

            default:
                cout << "Invalid choice!\n";
        }

    } while (choice != 0);

    WSACleanup();

    return 0;
}
// g++ dns.cpp -o dns.exe  -lws2_32//