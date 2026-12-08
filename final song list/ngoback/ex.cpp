


GO-BACK-N ARQ PROGRAM – CODE EXPLANATION

This document explains the Go-Back-N Sliding Window Protocol program
written in C++ using UDP sockets on Windows. It covers the purpose of
each user-defined function, library function, socket function, variable,
and important statement.

1. WHAT THE PROGRAM DOES

The program transfers 10 data packets from a sender process to a
receiver process using UDP.

Configuration: - Sender port: 55001 - Receiver port: 55002 - Total
packets: 10 - Window size: 4 - Timeout: 2 seconds - Packet with sequence
number 2 is intentionally dropped once.

The sender and receiver run as separate program instances. The receiver
is started in one terminal and the sender in another. Both communicate
through the loopback IP address 127.0.0.1.

The program uses UDP, so it does not automatically provide reliable
delivery. The application implements sequence numbers, acknowledgements,
timeout handling, and retransmission.

2. HEADER FILES

#include Purpose: Provides standard input/output facilities. Important
items: - cout: prints output to the terminal. - endl: ends the current
line and flushes the output stream.

#include Purpose: Provides the C++ string class and string operations.
Used for constructing DATA and ACK messages.

#include Purpose: Provides string-stream classes. The program uses
istringstream to extract separate fields from a received message.
Example: Message: DATA 2 Packet_2 Extracted fields: type = DATA seq = 2
payload = Packet_2

#include <winsock2.h> Purpose: Provides the Windows Winsock socket API.
Important items include: - SOCKET - socket() - bind() - sendto() -
recvfrom() - closesocket() - WSAStartup() - WSACleanup() - select() -
sockaddr_in - htons() - FD_ZERO() - FD_SET()

#include <ws2tcpip.h> Purpose: Provides additional TCP/IP functions and
definitions. The program uses inet_pton() to convert an IPv4 address
from text to binary form.

#pragma comment(lib, “Ws2_32.lib”) This is a Microsoft Visual C++
compiler directive that requests linking with the Winsock library. When
compiling with MinGW g++, use -lws2_32 on the command line instead.

using namespace std; Allows standard-library names such as string, cout,
and endl to be used without writing std:: before each one.

3. CONSTANTS

SENDER_PORT = 55001 The local UDP port on which the sender socket is
bound.

RECEIVER_PORT = 55002 The UDP port on which the receiver listens for
DATA packets.

TOTAL_PACKETS = 10 The total number of data packets to be transferred.
Sequence numbers in this program are 0 through 9.

WINDOW_SIZE = 4 The maximum number of unacknowledged packets the sender
may have outstanding at one time.

TIMEOUT_SECONDS = 2 The maximum time select() waits for an ACK before
the sender treats the wait as a timeout.

4. USER-DEFINED FUNCTION: sender()

Purpose: Controls the sending side of the Go-Back-N protocol. It creates
the sender socket, sends packets within the window, waits for ACKs,
advances the window, and retransmits after a timeout.

A. Create the UDP socket SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

socket() creates a communication endpoint. Arguments: - AF_INET: use
IPv4. - SOCK_DGRAM: use UDP datagrams. - 0: choose the default protocol
for the selected socket type, which is UDP here. The returned socket
handle is stored in sock.

SOCKET: A Windows data type used to hold a socket handle.

B. Prepare address structures sockaddr_in local{}, receiver{};

sockaddr_in: A structure that stores IPv4 socket address information,
including address family, port, and IP address.

local: Stores the sender’s local address and port.

receiver: Stores the destination receiver’s address and port.

The empty braces {} initialize the structures to zero.

C. Set the sender’s local address local.sin_family = AF_INET;

sin_family identifies the address family. AF_INET means IPv4.

    local.sin_port = htons(SENDER_PORT);

sin_port stores the port number. htons() means Host To Network Short. It
converts a 16-bit port number into network byte order (big-endian).

    local.sin_addr.s_addr = INADDR_ANY;

INADDR_ANY means the socket can bind to any available local IPv4
interface.

D. Bind the sender socket bind(sock, (sockaddr*)&local, sizeof(local));

bind() assigns the local address and port to the socket. Arguments: -
sock: socket to bind. - (sockaddr*)&local: address structure converted
to the general sockaddr pointer type expected by bind(). -
sizeof(local): size of the address structure.

The sender is therefore bound to UDP port 55001.

E. Set the receiver’s destination address receiver.sin_family = AF_INET;
Sets IPv4.

    receiver.sin_port = htons(RECEIVER_PORT);

Sets destination port 55002 in network byte order.

    inet_pton(AF_INET, "127.0.0.1", &receiver.sin_addr);

inet_pton() means presentation-to-network conversion. It converts the
text IP address 127.0.0.1 into binary network format. 127.0.0.1 is the
loopback address, so both programs communicate on the same computer.

F. Initialize sliding-window variables int base = 0; base is the
sequence number of the oldest packet that has not yet been cumulatively
acknowledged.

    int nextSeq = 0;

nextSeq is the sequence number that will be assigned to the next new
packet sent.

At the beginning: base = 0 nextSeq = 0

G. Outer sending loop while (base < TOTAL_PACKETS)

The sender continues while there are packets that have not yet been
acknowledged. When base becomes 10, all packets 0 through 9 have been
acknowledged and the loop ends.

H. Inner window loop while (nextSeq < base + WINDOW_SIZE && nextSeq <
TOTAL_PACKETS)

This condition ensures: - nextSeq is inside the current sending
window. - nextSeq is less than the total number of packets.

For example, if base = 0 and WINDOW_SIZE = 4, the sender can send
sequence numbers 0, 1, 2, and 3.

I. Construct the DATA message string packet = “DATA” +
to_string(nextSeq) + ” Packet_” + to_string(nextSeq);

to_string() converts an integer into a string. For nextSeq = 2, the
message becomes: DATA 2 Packet_2

The message contains: - DATA: message type. - 2: sequence number. -
Packet_2: example payload.

J. Send the DATA packet sendto(sock, packet.c_str(), (int)packet.size(),
0, (sockaddr*)&receiver, sizeof(receiver));

sendto() sends a UDP datagram to a destination address. Arguments: -
sock: sender socket. - packet.c_str(): pointer to the message as a
C-style character array. - packet.size(): number of message bytes. - 0:
default sending flags. - receiver address: destination address and
port. - sizeof(receiver): size of the destination address structure.

c_str() returns a null-terminated C-style representation of the string.
The null terminator is not included in packet.size().

K. Move to the next sequence number nextSeq++;

Increments nextSeq so the next new packet gets the next sequence number.

L. Prepare to wait for an ACK fd_set readSet; FD_ZERO(&readSet);
FD_SET(sock, &readSet);

fd_set: A Winsock structure used to hold sockets that select() should
monitor.

FD_ZERO(): Clears the socket set.

FD_SET(): Adds sock to the set of sockets to monitor for readability.

M. Configure the timeout timeval timeout{}; timeout.tv_sec =
TIMEOUT_SECONDS;

timeval: A structure used by select() to specify a waiting period.

tv_sec: Number of seconds to wait. Here it is 2 seconds.

N. Wait for incoming data int result = select(0, &readSet, NULL, NULL,
&timeout);

select() waits until a socket becomes readable, an error occurs, or the
timeout expires.

Arguments: - First argument: ignored by Winsock; 0 is conventionally
supplied. - &readSet: sockets to monitor for incoming data. - NULL: no
sockets are being monitored for writing. - NULL: no sockets are being
monitored for exceptional conditions. - &timeout: maximum waiting time.

Return values: - Greater than 0: one or more monitored sockets are
ready. - 0: timeout expired. - SOCKET_ERROR: an error occurred.

O. Receive an ACK char buffer[1024] = {}; sockaddr_in from{}; int
fromLen = sizeof(from);

buffer: Memory area in which the received ACK text is stored.

from: Stores the address of the machine/process that sent the ACK.

fromLen: Stores the size of the sender address structure.

    int bytes = recvfrom(sock, buffer, sizeof(buffer) - 1,
                         0, (sockaddr*)&from, &fromLen);

recvfrom() receives a UDP datagram. Arguments: - sock: socket receiving
the ACK. - buffer: memory in which to store the message. -
sizeof(buffer) - 1: maximum number of bytes to receive, leaving room for
a string terminator. - 0: default flags. - from: receives the source
address. - fromLen: receives the source address length.

P. Terminate the received string buffer[bytes] = ‘\0’;

Adds the C-style string terminator after the received bytes, provided
bytes is positive and within the buffer size.

Q. Parse the ACK string type; int ack; istringstream input(buffer);
input >> type >> ack;

istringstream: Creates an input stream from the received string.

The extraction operator >> reads whitespace-separated fields. For
message “ACK 3”: type becomes “ACK” ack becomes 3.

R. Validate and process the ACK if (type == “ACK”) { if (ack >= base &&
ack < TOTAL_PACKETS) { base = ack + 1; } }

The program first checks that the message type is ACK. It then checks
that the ACK is not older than base and is below TOTAL_PACKETS. base =
ack + 1 moves the sending window past the last cumulatively acknowledged
packet.

For example, ACK 3 means packets 0 through 3 have been received in
order, so base becomes 4.

A stronger validation should also ensure ack < nextSeq, because an ACK
must not acknowledge a packet that has not yet been transmitted.

S. Timeout and Go-Back-N retransmission else { cout << “TIMEOUT! No ACK
received for window.”; nextSeq = base; }

This branch runs when select() returns 0. The sender resets nextSeq to
base. The next pass through the inner loop retransmits from the oldest
unacknowledged packet, then sends the remaining packets that fit in the
current window.

This is the Go-Back-N retransmission behaviour.

T. Finish sender closesocket(sock);

closesocket() closes the Windows socket and releases its socket
resources.

5. USER-DEFINED FUNCTION: receiver()

Purpose: Controls the receiving side. It binds to the receiver port,
receives DATA messages, checks sequence numbers, simulates loss of
sequence number 2 once, discards out-of-order packets, and sends
cumulative ACKs.

A. Create the receiver socket SOCKET sock = socket(AF_INET, SOCK_DGRAM,
0);

Creates an IPv4 UDP socket.

B. Prepare the local address sockaddr_in local{};

Creates and zero-initializes the IPv4 address structure.

    local.sin_family = AF_INET;

Sets IPv4.

    local.sin_port = htons(RECEIVER_PORT);

Sets receiver port 55002 in network byte order.

    local.sin_addr.s_addr = INADDR_ANY;

Allows the socket to receive on any local IPv4 interface.

C. Bind the receiver socket bind(sock, (sockaddr*)&local,
sizeof(local));

Associates the receiver socket with UDP port 55002. The receiver can now
receive datagrams sent to that port.

D. Initialize receiver variables int expected = 0;

expected stores the sequence number of the next packet the receiver is
waiting for. Initially, the receiver expects packet 0.

    bool dropped = false;

dropped is a Boolean variable used for the packet-loss simulation. false
means the intentional loss has not happened yet. true means the
intentional loss has already been simulated.

E. Receiver loop while (expected < TOTAL_PACKETS)

The receiver continues until it has accepted all packets in order. When
expected becomes 10, packets 0 through 9 have been accepted.

F. Prepare receive buffer and source address char buffer[1024] = {};
sockaddr_in senderAddress{}; int senderLen = sizeof(senderAddress);

buffer stores the incoming DATA message. senderAddress stores the source
address and port of the sender. senderLen stores the address structure
length.

G. Receive a DATA datagram int bytes = recvfrom(sock, buffer,
sizeof(buffer) - 1, 0, (sockaddr*)&senderAddress, &senderLen);

recvfrom() waits for a UDP datagram and copies it into buffer. It also
records the sender’s address so that the receiver can send an ACK back
to the correct source.

H. Check received byte count if (bytes <= 0) continue;

If no usable bytes were received, continue to the next iteration of the
receiver loop.

    buffer[bytes] = '\0';

Adds a null terminator so the buffer can be treated as a C-style string.

I. Extract message fields string type, payload; int seq; istringstream
input(buffer); input >> type >> seq >> payload;

For a message such as: DATA 4 Packet_4

The variables become: type = DATA seq = 4 payload = Packet_4

J. Check message type if (type != “DATA”) continue;

The receiver processes only messages whose type is DATA. Other message
types are ignored.

K. Simulate loss of packet 2 if (seq == 2 && !dropped) { dropped = true;
continue; }

If sequence number 2 arrives for the first time, the receiver
intentionally discards it. dropped becomes true so that a later
retransmission of packet 2 is not discarded again.

The continue statement skips the rest of this loop iteration. Therefore,
no ACK is sent for this intentionally discarded packet.

This is application-level simulated packet loss. Wireshark can still
capture the UDP datagram because it reaches the computer’s network stack
before the application discards it.

L. Check whether the packet is in order if (seq == expected) {
expected++; } else { cout << “Out-of-order packet discarded.”; }

If seq equals expected, the packet is the next packet required. The
receiver accepts it and increments expected.

If seq does not equal expected, the packet is out of order or is a
duplicate, so it is discarded.

Example: expected = 2 Received seq = 3 Since 3 is not equal to 2, packet
3 is discarded. expected remains 2.

M. Calculate cumulative ACK int ack = expected - 1;

expected identifies the next packet required. expected - 1 identifies
the last correctly received in-order packet.

Example: expected = 3 ack = 2

The receiver sends ACK 2, meaning all packets through sequence number 2
have been accepted.

If expected is 0, expected - 1 is -1. This program does not send an ACK
for the intentionally dropped first packet because the loss branch uses
continue. In other situations, a receiver that has not accepted any
packet would need a defined initial-ACK convention.

N. Construct ACK message string response = “ACK” + to_string(ack);

For ack = 2, the message becomes: ACK 2

O. Send the ACK sendto(sock, response.c_str(), (int)response.size(), 0,
(sockaddr*)&senderAddress, senderLen);

sendto() sends the ACK to the sender’s address and port. The sender
address was obtained from recvfrom().

P. Finish receiver closesocket(sock);

Closes the receiver socket after all packets have been accepted.

6. MAIN FUNCTION

    int main(int argc, char* argv[])

main() is the entry point of the C++ program.

argc: Number of command-line arguments.

argv: Array containing the command-line argument strings.

Example command: gobackn.exe sender

argv[0] is the program name. argv[1] is “sender”.

A. Initialize Winsock WSADATA wsa;

WSADATA is a structure used by Winsock to return information about the
initialized Winsock implementation.

    WSAStartup(MAKEWORD(2, 2), &wsa)

WSAStartup() initializes the Winsock library. MAKEWORD(2, 2) requests
Winsock version 2.2. It must be called before using Winsock socket
functions.

If initialization fails, the program prints an error and exits.

B. Select program mode if (argc < 2)

Checks whether the user supplied a mode argument. If not, the program
prints usage instructions.

    else if (string(argv[1]) == "sender")

If the argument is sender, calls sender().

    else if (string(argv[1]) == "receiver")

If the argument is receiver, calls receiver().

    else

If the argument is neither sender nor receiver, prints an invalid-mode
message.

C. Clean up Winsock WSACleanup();

WSACleanup() releases resources used by the Winsock library. It should
be called after socket work is finished.

    return 0;

Returns 0 to indicate normal program termination.

7. IMPORTANT C++ AND WINSOCK FUNCTIONS – QUICK REFERENCE

socket(): Creates a socket.

bind(): Associates a socket with a local IP address and port.

sendto(): Sends a UDP datagram to a specified destination.

recvfrom(): Receives a UDP datagram and can report the sender’s address.

select(): Waits for socket readiness, with an optional timeout.

closesocket(): Closes a Windows socket.

WSAStartup(): Initializes Winsock.

WSACleanup(): Cleans up Winsock resources.

htons(): Converts a 16-bit value from host byte order to network byte
order.

inet_pton(): Converts an IP address from presentation/text format to
network/binary format.

FD_ZERO(): Clears a socket set.

FD_SET(): Adds a socket to a socket set.

to_string(): Converts a number into a C++ string.

c_str(): Returns a pointer to a null-terminated character representation
of a string.

size(): Returns the number of characters in a string.

istringstream: Reads and extracts fields from a string as if it were an
input stream.

sizeof(): Returns the size in bytes of a type or object.

continue: Skips the rest of the current loop iteration and starts the
next iteration.

8. IMPORTANT VARIABLES – QUICK REFERENCE

Sender: sock = sender’s UDP socket. local = sender’s local address
structure. receiver = receiver’s destination address structure. base =
oldest unacknowledged sequence number. nextSeq = next sequence number to
send. packet = outgoing DATA message. readSet = socket set monitored by
select(). timeout = maximum wait time for an ACK. buffer = incoming ACK
message. ack = cumulative acknowledgement number.

Receiver: sock = receiver’s UDP socket. local = receiver’s local address
structure. expected = next sequence number expected. dropped = whether
the intentional packet loss has happened. buffer = incoming DATA
message. senderAddress = source address of the DATA packet. seq =
received packet’s sequence number. payload = received packet payload.
ack = cumulative acknowledgement number. response = outgoing ACK
message.

Main: argc = number of command-line arguments. argv = command-line
arguments. wsa = Winsock initialization information.

9. COMPILATION AND EXECUTION

Compile with MinGW g++ on Windows:

g++ gobackn.cpp -o gobackn.exe -lws2_32 -std=c++17

Open two terminals in the same directory.

Terminal 1 – start receiver first: ..exe receiver

Terminal 2 – start sender: ..exe sender

Wireshark display filter: udp.port == 55001 || udp.port == 55002

10. IMPORTANT CONCEPTS FOR VIVA

1.  Go-Back-N is a sliding-window ARQ protocol.

2.  The sender can transmit multiple packets before receiving
    acknowledgements.

3.  The receiver accepts only packets in the correct sequence.

4.  Out-of-order packets are discarded by this receiver implementation.

5.  ACKs are cumulative: ACK n confirms receipt of all packets up to n.

6.  If a timeout occurs, the sender restarts transmission from base.

7.  The sender’s base moves forward when a valid cumulative ACK is
    received.

8.  UDP itself does not provide retransmission or delivery guarantees;
    this program implements those mechanisms at the application level.

9.  The program uses 0-based sequence numbers: 0 through 9.

10. The intentional loss of sequence number 2 happens only once because
    of the dropped Boolean variable.

11. IMPORTANT LIMITATIONS OF THIS SAMPLE IMPLEMENTATION

-   The program is a teaching simulation, not a complete
    production-grade Go-Back-N implementation.
-   The sender uses select() with a timeout while waiting for an ACK.
    This is a simplified timer strategy rather than a carefully
    maintained timer for the oldest unacknowledged packet.
-   The sender should check socket(), bind(), sendto(), recvfrom(), and
    select() errors.
-   ACK validation should check that ack is less than nextSeq, so an ACK
    cannot acknowledge a packet that has not been transmitted.
-   The receiver’s packet-loss simulation drops sequence number 2 once.
    It does not simulate arbitrary network loss.
-   The DATA and ACK messages are plain text application messages
    carried inside UDP datagrams.
-   Because both processes use 127.0.0.1, this is a same-computer
    demonstration. For two different computers, use the receiver
    computer’s actual reachable IPv4 address and configure the relevant
    firewall rules and ports.

END OF DOCUMENT




