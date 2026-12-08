
#include <iostream>
#include <winsock2.h>  // Windows socket programming functions
#include <ws2tcpip.h> // DNS and IP conversion functions
#include <string>

using namespace std;

// ==========================================
// 1. FORWARD DNS LOOKUP: HOSTNAME TO IP
// ==========================================

void forwardLookup()
{
    string hostname;

    // Take domain name from user
    cout << "Enter hostname (e.g. google.com): ";
    cin >> hostname;

    // addrinfo stores information about the
    // addresses returned by DNS lookup
    addrinfo hints{}, *result = nullptr;

    // AF_UNSPEC allows both IPv4 and IPv6
    hints.ai_family = AF_UNSPEC;

    // SOCK_STREAM specifies TCP socket type
    hints.ai_socktype = SOCK_STREAM;

    // getaddrinfo() resolves hostname into IP addresses
    int status = getaddrinfo(
        hostname.c_str(), nullptr, &hints, &result
    );

    // Check whether DNS lookup was successful
    if (status != 0)
    {
        cout << "DNS lookup failed: "
             << gai_strerrorA(status) << endl;
        return;
    }

    cout << "\nIP Addresses:\n";

    // Traverse through all returned IP addresses
    for (addrinfo *p = result; p != nullptr; p = p->ai_next)
    {
        char ip[INET6_ADDRSTRLEN];

        void *address;

        // If address is IPv4
        if (p->ai_family == AF_INET)
        {
            sockaddr_in *ipv4 =
                (sockaddr_in *)p->ai_addr;

            address = &(ipv4->sin_addr);
        }

        // If address is IPv6
        else if (p->ai_family == AF_INET6)
        {
            sockaddr_in6 *ipv6 =
                (sockaddr_in6 *)p->ai_addr;

            address = &(ipv6->sin6_addr);
        }

        // Ignore any other address family
        else
        {
            continue;
        }

        // Convert binary IP address into readable text
        inet_ntop(
            p->ai_family,
            address,
            ip,
            sizeof(ip)
        );

        // Display IP address
        cout << ip << endl;
    }

    // Release memory allocated by getaddrinfo()
    freeaddrinfo(result);
}


// ==========================================
// 2. REVERSE DNS LOOKUP: IP TO HOSTNAME
// ==========================================

void reverseLookup()
{
    string ip;

    // Take IP address from user
    cout << "Enter IP address: ";
    cin >> ip;

    // sockaddr_storage can hold IPv4 or IPv6
    sockaddr_storage address{};

    int addressLength;

    // Try to interpret input as IPv4
    sockaddr_in *ipv4 =
        (sockaddr_in *)&address;

    if (InetPtonA(
            AF_INET,
            ip.c_str(),
            &(ipv4->sin_addr)
        ) == 1)
    {
        ipv4->sin_family = AF_INET;
        addressLength = sizeof(sockaddr_in);
    }

    // If not IPv4, check whether it is IPv6
    else
    {
        sockaddr_in6 *ipv6 =
            (sockaddr_in6 *)&address;

        if (InetPtonA(
                AF_INET6,
                ip.c_str(),
                &(ipv6->sin6_addr)
            ) != 1)
        {
            // Neither IPv4 nor IPv6
            cout << "Invalid IP address!\n";
            return;
        }

        ipv6->sin6_family = AF_INET6;
        addressLength = sizeof(sockaddr_in6);
    }

    char hostname[NI_MAXHOST];

    // getnameinfo() performs reverse DNS lookup
    int status = getnameinfo(
        (sockaddr *)&address,
        addressLength,
        hostname,
        sizeof(hostname),
        nullptr,
        0,
        NI_NAMEREQD
    );

    // Check whether reverse lookup succeeded
    if (status != 0)
    {
        cout << "Reverse DNS lookup failed.\n";
        cout << "No hostname record found for this IP.\n";
    }

    else
    {
        // Display the resolved hostname
        cout << "\nHostname: " << hostname << endl;
    }
}


// ==========================================
// 3. MAIN FUNCTION
// ==========================================

int main()
{
    WSADATA wsa;

    // Initialize Windows Winsock library
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
    {
        cout << "Winsock initialization failed!\n";
        return 1;
    }

    int choice;

    // Menu-driven program
    do
    {
        cout << "\n===== DNS LOOKUP PROGRAM =====\n";
        cout << "1. Hostname to IP Address\n";
        cout << "2. IP Address to Hostname\n";
        cout << "0. Exit\n";

        cout << "Enter your choice: ";
        cin >> choice;

        // Execute function according to user choice
        switch (choice)
        {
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

    // Release Winsock resources
    WSACleanup();

    return 0;
}

// Compilation:
// g++ dns.cpp -o dns.exe -lws2_32
//
// Execution:
// .\dns.exe
