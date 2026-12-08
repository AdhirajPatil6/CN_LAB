
#include <iostream>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cmath>
#include <sstream>
#include <string>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

const int PORT = 8080;
const double PI = 3.14159265358979323846;

// Send complete message
bool sendAll(SOCKET s, const char* data, int len) {
    int total = 0;

    while (total < len) {
        int n = send(s, data + total, len - total, 0);
        if (n <= 0) return false;
        total += n;
    }
    return true;
}

// Receive one line
bool recvLine(SOCKET s, string& msg) {
    msg.clear();
    char ch;

    while (true) {
        int n = recv(s, &ch, 1, 0);

        if (n <= 0) return false;
        if (ch == '\n') return true;

        msg += ch;
        if (msg.size() > 1024) return false;
    }
}

// Send one line
bool sendLine(SOCKET s, string msg) {
    msg += '\n';
    return sendAll(s, msg.c_str(), (int)msg.size());
}

// Perform calculation
string calculate(string request) {

    stringstream ss(request);

    int type, op;
    double a, b, result = 0;

    ss >> type >> op >> a;

    if (ss.fail())
        return "ERROR Invalid input";

    if (type == 1) {

        ss >> b;

        if (ss.fail())
            return "ERROR Missing operand";

        switch (op) {
            case 1: result = a + b; break;
            case 2: result = a - b; break;
            case 3: result = a * b; break;

            case 4:
                if (b == 0)
                    return "ERROR Division by zero";
                result = a / b;
                break;

            case 5:
                if (b == 0)
                    return "ERROR Modulo by zero";
                if (a != (long long)a || b != (long long)b)
                    return "ERROR Modulo requires integers";
                result = fmod(a, b);
                break;

            default:
                return "ERROR Invalid arithmetic operation";
        }
    }

    else if (type == 2) {

        // Trigonometric input is in degrees
        double radians = a * PI / 180.0;

        switch (op) {
            case 1: result = sin(radians); break;
            case 2: result = cos(radians); break;

            case 3:
                if (fabs(cos(radians)) < 1e-12)
                    return "ERROR Tangent undefined";
                result = tan(radians);
                break;

            default:
                return "ERROR Invalid trigonometric operation";
        }
    }

    else {
        return "ERROR Invalid calculator type";
    }

    ostringstream output;
    output.precision(10);
    output << result;

    return output.str();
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

    cout << "Server waiting for client...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Accept failed\n";
        closesocket(serverSocket);
        return;
    }

    cout << "Client connected!\n";

    string request;

    while (recvLine(clientSocket, request)) {

        if (request == "EXIT")
            break;

        cout << "Received: " << request << endl;

        string result = calculate(request);

        sendLine(clientSocket, result);

        cout << "Result: " << result << endl;
    }

    cout << "Client disconnected\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
}

// CLIENT MODE
void clientMode() {

    string ip;

    cout << "Enter Server IP: ";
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

    int type, op;
    double a, b;
    string request, response;

    while (true) {

        cout << "\n1. Arithmetic Calculator\n";
        cout << "2. Trigonometric Calculator\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";
        cin >> type;

        if (type == 3) {
            sendLine(clientSocket, "EXIT");
            break;
        }

        if (type == 1) {

            cout << "\n1. Addition\n";
            cout << "2. Subtraction\n";
            cout << "3. Multiplication\n";
            cout << "4. Division\n";
            cout << "5. Modulo\n";

            cout << "Select operation: ";
            cin >> op;

            if (op < 1 || op > 5) {
                cout << "Invalid operation\n";
                continue;
            }

            cout << "Enter two numbers: ";
            cin >> a >> b;

            ostringstream ss;
            ss << type << " " << op << " " << a << " " << b;
            request = ss.str();
        }

        else if (type == 2) {

            cout << "\n1. Sine\n";
            cout << "2. Cosine\n";
            cout << "3. Tangent\n";

            cout << "Select operation: ";
            cin >> op;

            if (op < 1 || op > 3) {
                cout << "Invalid operation\n";
                continue;
            }

            cout << "Enter angle in degrees: ";
            cin >> a;

            ostringstream ss;
            ss << type << " " << op << " " << a;
            request = ss.str();
        }

        else {
            cout << "Invalid choice\n";
            continue;
        }

        if (!sendLine(clientSocket, request)) {
            cout << "Sending failed\n";
            break;
        }

        if (!recvLine(clientSocket, response)) {
            cout << "Server disconnected\n";
            break;
        }

        cout << "Server Result: " << response << endl;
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
//g++ calculator.cpp -o calculator.exe -lws2_32//
//tcp.port==8080//
//ip adress//
