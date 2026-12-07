
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

using namespace std;

#define PORT 5009
#define BUFFER_SIZE 1024

SOCKET clientSocket;

bool sendMessage(SOCKET sock, const string& message) {
    string data = message + "\n";
    int totalSent = 0;

    while (totalSent < (int)data.length()) {
        int sent = send(sock, data.c_str() + totalSent,
                        (int)data.length() - totalSent, 0);

        if (sent == SOCKET_ERROR || sent == 0) {
            return false;
        }

        totalSent += sent;
    }

    return true;
}

DWORD WINAPI receiveMessages(LPVOID param) {
    SOCKET sock = (SOCKET)param;
    char buffer[BUFFER_SIZE];
    string pending;

    while (true) {
        int bytesReceived = recv(sock, buffer, BUFFER_SIZE - 1, 0);

        if (bytesReceived <= 0) {
            cout << "\nConnection closed by peer.\n";
            break;
        }

        buffer[bytesReceived] = '\0';
        pending += buffer;

        size_t pos;

        while ((pos = pending.find('\n')) != string::npos) {
            string message = pending.substr(0, pos);
            pending.erase(0, pos + 1);

            if (!message.empty()) {
                cout << "\nPeer: " << message << "\nYou: " << flush;
            }
        }
    }

    return 0;
}

void chat(SOCKET sock) {
    HANDLE receiverThread = CreateThread(
        NULL, 0, receiveMessages, (LPVOID)sock, 0, NULL
    );

    if (receiverThread == NULL) {
        cout << "Unable to create receiver thread.\n";
        closesocket(sock);
        return;
    }

    cout << "\nChat connected successfully!\n";
    cout << "Type messages to chat.\n";
    cout << "Type /exit to leave the chat.\n\n";

    string message;

    while (true) {
        cout << "You: ";
        getline(cin, message);

        if (message == "/exit") {
            break;
        }

        if (message.empty()) {
            continue;
        }

        if (!sendMessage(sock, message)) {
            cout << "Message sending failed.\n";
            break;
        }
    }

    shutdown(sock, SD_BOTH);

    WaitForSingleObject(receiverThread, INFINITE);
    CloseHandle(receiverThread);
    closesocket(sock);
}

void startServer() {
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket == INVALID_SOCKET) {
        cout << "Server socket creation failed.\n";
        return;
    }

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddress,
             sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Bind failed. Port may already be in use.\n";
        closesocket(serverSocket);
        return;
    }

    if (listen(serverSocket, 1) == SOCKET_ERROR) {
        cout << "Listen failed.\n";
        closesocket(serverSocket);
        return;
    }

    cout << "Server is waiting for a client on port "
         << PORT << "...\n";

    SOCKET sock = accept(serverSocket, NULL, NULL);

    if (sock == INVALID_SOCKET) {
        cout << "Client connection failed.\n";
        closesocket(serverSocket);
        return;
    }

    cout << "Client connected!\n";

    closesocket(serverSocket);
    chat(sock);
}

void startClient(const char* ipAddress) {
    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    if (sock == INVALID_SOCKET) {
        cout << "Client socket creation failed.\n";
        return;
    }

    sockaddr_in serverAddress = {};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(PORT);
    serverAddress.sin_addr.s_addr = inet_addr(ipAddress);

    if (serverAddress.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid IP address.\n";
        closesocket(sock);
        return;
    }

    cout << "Connecting to server...\n";

    if (connect(sock, (sockaddr*)&serverAddress,
                sizeof(serverAddress)) == SOCKET_ERROR) {
        cout << "Connection failed. Check server and IP address.\n";
        closesocket(sock);
        return;
    }

    cout << "Connected to server!\n";
    chat(sock);
}

int main(int argc, char* argv[]) {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed.\n";
        return 1;
    }

    if (argc < 2) {
        cout << "Usage:\n";
        cout << "Server: 18s.exe server\n";
        cout << "Client: 18s.exe client [server-IP]\n";

        WSACleanup();
        return 0;
    }

    string mode = argv[1];

    if (mode == "server") {
        startServer();
    }
    else if (mode == "client") {
        const char* ip = (argc >= 3) ? argv[2] : "127.0.0.1";
        startClient(ip);
    }
    else {
        cout << "Invalid mode. Use server or client.\n";
    }

    WSACleanup();
    return 0;
}




/*
PRACTICAL 18 – TCP MULTITHREADED CHAT AND WIRESHARK

1. Open PowerShell:
   cd D:\cn_exam_practical\14_th

2. Compile:
   g++ -std=c++14 18.cpp -o 18.exe -lws2_32 -pthread

3. Open Wireshark:
   Select "Adapter for loopback traffic capture".
   Start capture and apply filter: tcp.port == 5009

4. Terminal 1 (Server):
   .\18.exe server

5. Terminal 2 (Client):
   .\18.exe client

6. Send messages from both terminals:
   Server: Hello, How are you?
   Client: Hello Server, I am fine!

7. Send multiple messages simultaneously to
   demonstrate multithreading.

8. Type "exit" in either terminal to end chat.
   Press Enter in the other terminal if required.

9. In Wireshark, observe TCP handshake, chat messages,
   ACK and connection termination.
   Right-click packet -> Follow -> TCP Stream.

10. Stop capture and save as chat_capture.pcapng.

Result: TCP multithreaded chat was implemented and
packets were analyzed using Wireshark.
*/