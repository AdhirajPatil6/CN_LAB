





















PRACTICAL 5 – ONE-BIT ARQ (STOP-AND-WAIT ARQ) RECEIVER CODE EXPLANATION

Purpose

The receiver program is the receiving side of a One-Bit ARQ /
Stop-and-Wait ARQ simulation. It receives UDP frames from the sender,
checks their sequence numbers, accepts new frames, discards duplicate
frames, and sends ACKs. It deliberately drops the first ACK for sequence
number 0 to demonstrate timeout and retransmission.

1. Header files

#include Provides cout for displaying messages.

#include <winsock2.h> Provides Windows socket programming functions such
as socket(), bind(), recvfrom(), sendto(), and closesocket().

#include Provides the C++ string type.

using namespace std; Allows cout and string to be used without writing
std::.

#pragma comment(lib, “ws2_32.lib”) This is a Visual C++ linker
directive. When compiling with g++, the equivalent library linking is
done using -lws2_32.

2. Initialize Winsock

WSADATA wsa; WSAStartup(MAKEWORD(2, 2), &wsa);

WSADATA stores information about the Winsock implementation. WSAStartup
initializes the Windows socket library and requests Winsock 2.2. It must
be called before using Winsock socket functions.

3. Create a UDP socket

SOCKET server = socket(AF_INET, SOCK_DGRAM, 0);

AF_INET selects IPv4. SOCK_DGRAM selects UDP. 0 lets the system select
the protocol associated with UDP. The created socket is stored in
server.

UDP is connectionless. It does not use the TCP three-way handshake.

4. Configure the receiver address

sockaddr_in addr{}; addr.sin_family = AF_INET; addr.sin_port =
htons(54001); addr.sin_addr.s_addr = INADDR_ANY;

sockaddr_in stores an IPv4 address. AF_INET specifies IPv4. htons(54001)
sets port 54001 in network byte order. INADDR_ANY means the receiver can
accept datagrams addressed to any local network interface.

5. Bind the socket

bind(server, (sockaddr*)&addr, sizeof(addr));

bind() associates the receiver socket with port 54001. The receiver will
wait for UDP datagrams addressed to this port.

6. Initialize ARQ variables

int expectedSeq = 0; bool droppedFirstAck = false;

expectedSeq is the sequence number the receiver expects next. It starts
at 0. In One-Bit ARQ, sequence numbers alternate between 0 and 1.

droppedFirstAck records whether the receiver has already simulated
dropping the first ACK 0. It starts false and becomes true after that
ACK is dropped.

7. Wait for incoming frames

while (true) { char buffer[1024] = {0}; sockaddr_in senderAddr{}; int
senderLen = sizeof(senderAddr);

    int n = recvfrom(server, buffer, sizeof(buffer) - 1, 0,
                     (sockaddr*)&senderAddr, &senderLen);

    if (n <= 0) continue;

}

The while loop keeps the receiver running. buffer stores the incoming
datagram. senderAddr stores the sender’s address so the receiver can
reply to it. recvfrom() receives one UDP datagram and returns the number
of bytes received. If n is not positive, the loop skips processing and
waits again.

8. Convert the datagram and check for END

string frame(buffer, n);

if (frame == “END”) { cout << “Transmission completed.\n”; break; }

The received bytes are converted into a C++ string. If the sender sends
END, the receiver prints the completion message and leaves the receiving
loop.

9. Extract the sequence number and data

int seq = frame[0] - ‘0’; string data = frame.substr(2);

The frame format is: sequence-number|data

For example: 0|Hello

frame[0] is the character ‘0’. Subtracting the character ‘0’ converts it
to integer 0. Similarly, ‘1’ becomes integer 1.

substr(2) extracts the data starting at index 2. For 0|Hello, the data
becomes Hello.

10. Check whether the frame is new or a duplicate

if (seq == expectedSeq) { cout << “Accepted data:” << data << endl;
expectedSeq = 1 - expectedSeq; } else { cout << “Duplicate frame.
Discarding data.\n”; }

If the received sequence number matches expectedSeq, the receiver
accepts the data and toggles the expected sequence number.

The expression 1 - expectedSeq changes 0 to 1 and 1 to 0.

If the sequence number does not match, the receiver treats the frame as
a duplicate and does not accept its data again. This prevents duplicate
delivery when a sender retransmits because an ACK was lost.

11. Simulate loss of the first ACK 0

if (seq == 0 && !droppedFirstAck) { cout << “Simulating lost ACK 0!\n”;
droppedFirstAck = true; continue; }

This condition is true only when the received sequence number is 0 and
the first ACK 0 has not yet been dropped.

The receiver prints a message, marks the simulated loss as completed,
and uses continue to skip the ACK-sending code for this iteration.

Therefore, ACK 0 is deliberately not sent. The sender will wait until
its ACK timeout occurs and then retransmit the same frame.

When that retransmitted frame arrives, the receiver has already changed
expectedSeq to 1. It recognizes sequence number 0 as a duplicate,
discards the data, and proceeds to send ACK 0.

12. Create and send the ACK

string ack = “ACK” + to_string(seq);

sendto(server, ack.c_str(), ack.size(), 0, (sockaddr*)&senderAddr,
senderLen);

cout << “Sent” << ack << endl;

to_string(seq) converts the sequence number to text. For sequence number
0, the ACK is ACK0; for sequence number 1, it is ACK1.

sendto() sends the ACK through the receiver’s UDP socket to the sender
address recorded by recvfrom().

13. Close the socket and clean up

closesocket(server); WSACleanup(); return 0;

closesocket() closes the UDP socket. WSACleanup() releases Winsock
resources. return 0 indicates that the program has ended successfully.

OVERALL WORKING EXAMPLE

Assume the sender sends frame 0|Hello.

1.  Receiver gets frame 0|Hello.
2.  expectedSeq is 0, so the receiver accepts Hello.
3.  Receiver changes expectedSeq to 1.
4.  The program deliberately drops ACK0.
5.  Sender does not receive ACK0 and times out.
6.  Sender retransmits 0|Hello.
7.  Receiver sees sequence number 0, but now expects 1.
8.  Receiver identifies the retransmission as a duplicate and does not
    accept Hello again.
9.  Since the first ACK has already been dropped, receiver sends ACK0.
10. Sender receives ACK0 and moves on to the next frame, sequence number
    1.

KEY VIVA POINTS

-   This is One-Bit ARQ, also called Stop-and-Wait ARQ.
-   The sender’s window size is 1: it waits for an ACK before sending
    the next new frame.
-   Sequence numbers alternate between 0 and 1.
-   The receiver uses expectedSeq to detect new frames and duplicates.
-   ACK means acknowledgement.
-   The first ACK0 is deliberately dropped to demonstrate
    retransmission.
-   A retransmitted frame is not delivered to the application twice.
-   UDP is connectionless and does not guarantee delivery by itself.
-   recvfrom() receives a UDP datagram; sendto() sends a UDP datagram.
-   The receiver listens on UDP port 54001.
-   The Wireshark display filter for this practical is: udp.port ==
    54001

Note:

The original code assumes that every non-END frame has the format
“0|data” or “1|data”. It does not validate malformed or empty frames,
and it does not check the return values of WSAStartup(), socket(),
bind(), sendto(), or other Winsock calls. These are possible
improvements, but they do not change the basic ARQ logic explained
above.




