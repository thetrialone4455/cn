
#include <iostream>
#include <string>
#include <cstdlib>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

using namespace std;

#define BUFFER_SIZE 4096

volatile LONG running = 1;

struct ThreadData {
    SOCKET sock;
};

DWORD WINAPI receiveMessages(LPVOID param) {
    ThreadData* data = (ThreadData*)param;
    SOCKET sock = data->sock;

    char buffer[BUFFER_SIZE];

    while (InterlockedCompareExchange(&running, 1, 1)) {
        sockaddr_in sender = {};
        int senderLen = sizeof(sender);

        int n = recvfrom(
            sock, buffer, BUFFER_SIZE - 1, 0,
            (sockaddr*)&sender, &senderLen
        );

        if (n == SOCKET_ERROR) {
            int error = WSAGetLastError();

            if (error == WSAETIMEDOUT) {
                continue;
            }

            if (!InterlockedCompareExchange(&running, 1, 1)) {
                break;
            }

            cout << "\nReceiving failed.\n";
            InterlockedExchange(&running, 0);
            break;
        }

        buffer[n] = '\0';
        string message(buffer);

        if (message == "exit") {
            cout << "\nPeer ended the chat.\n";
            InterlockedExchange(&running, 0);
            break;
        }

        cout << "\nPeer: " << message << endl;
        cout << "You: " << flush;
    }

    return 0;
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        cout << "Usage: 19.exe local_port peer_port [peer_ip]\n";
        return 1;
    }

    int localPort = atoi(argv[1]);
    int peerPort = atoi(argv[2]);

    if (localPort <= 0 || localPort > 65535 ||
        peerPort <= 0 || peerPort > 65535) {
        cout << "Invalid port number.\n";
        return 1;
    }

    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock == INVALID_SOCKET) {
        cout << "Socket creation failed.\n";
        WSACleanup();
        return 1;
    }

    sockaddr_in local = {};
    local.sin_family = AF_INET;
    local.sin_port = htons(localPort);
    local.sin_addr.s_addr = INADDR_ANY;

    string peerIP = (argc >= 4) ? argv[3] : "127.0.0.1";

    sockaddr_in peer = {};
    peer.sin_family = AF_INET;
    peer.sin_port = htons(peerPort);
    peer.sin_addr.s_addr = inet_addr(peerIP.c_str());

    if (peer.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid peer IP address.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    if (bind(sock, (sockaddr*)&local, sizeof(local)) == SOCKET_ERROR) {
        cout << "Bind failed. Port may already be in use.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    DWORD timeout = 500;

    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO,
                   (const char*)&timeout, sizeof(timeout)) == SOCKET_ERROR) {
        cout << "Receive timeout setup failed.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    InterlockedExchange(&running, 1);

    ThreadData data;
    data.sock = sock;

    HANDLE receiver = CreateThread(
        NULL, 0, receiveMessages, &data, 0, NULL
    );

    if (receiver == NULL) {
        cout << "Receiver thread creation failed.\n";
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    cout << "\nUDP Chat Started Successfully\n";
    cout << "Local Port: " << localPort << endl;
    cout << "Peer Port: " << peerPort << endl;
    cout << "Peer IP: " << peerIP << endl;
    cout << "Type exit to stop chat.\n\n";

    string message;

    while (InterlockedCompareExchange(&running, 1, 1)) {
        cout << "You: ";

        if (!getline(cin, message)) {
            break;
        }

        if (!InterlockedCompareExchange(&running, 1, 1)) {
            break;
        }

        if (message.empty()) {
            continue;
        }

        if (message.size() > BUFFER_SIZE - 1) {
            cout << "Message too long. Maximum 4095 characters.\n";
            continue;
        }

        int sent = sendto(
            sock, message.c_str(), (int)message.size(), 0,
            (sockaddr*)&peer, sizeof(peer)
        );

        if (sent == SOCKET_ERROR) {
            cout << "Sending failed.\n";
            break;
        }

        if (message == "exit") {
            InterlockedExchange(&running, 0);
            break;
        }
    }

    InterlockedExchange(&running, 0);

    shutdown(sock, SD_BOTH);

    WaitForSingleObject(receiver, INFINITE);
    CloseHandle(receiver);

    closesocket(sock);
    WSACleanup();

    cout << "\nChat ended.\n";

    return 0;
}



/*
PRACTICAL 19 – UDP MULTITHREADED CHAT AND WIRESHARK

1. Open PowerShell:
   cd D:\cn_exam_practical\15_th

2. Compile:
   g++ -std=c++14 19.cpp -o 19.exe -lws2_32 -pthread

3. Open Wireshark:
   Select "Adapter for loopback traffic capture".
   Start capture and apply filter:
   udp.port == 5010 || udp.port == 5011

4. Terminal 1 (Peer 1):
   .\19.exe 5010 5011

5. Terminal 2 (Peer 2):
   .\19.exe 5011 5010

6. Send messages from both terminals:
   Peer 1: Hello Peer 2, How are you?
   Peer 2: Hello Peer 1, I am fine!

7. Send multiple messages simultaneously to
   demonstrate multithreading.

8. Type "exit" to end chat.
   Press Enter in the other terminal if required.
   If exit is lost, type exit in both terminals.

9. In Wireshark, observe UDP datagrams, port numbers
   and chat messages.
   Right-click packet -> Follow -> UDP Stream.

10. Stop capture and save as udp_chat_capture.pcapng.

Result: UDP multithreaded chat was implemented and
packets were analyzed using Wireshark.
*/