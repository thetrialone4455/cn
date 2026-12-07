
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>

using namespace std;

// Forward DNS Lookup: Domain to IP
void forwardLookup(string domain) {
    hostent* host = gethostbyname(domain.c_str());

    if (host == NULL) {
        cout << "Domain not found\n";
        return;
    }

    cout << "IP Address(es):\n";

    for (int i = 0; host->h_addr_list[i] != NULL; i++) {
        in_addr address;

        memcpy(&address, host->h_addr_list[i], sizeof(address));

        cout << inet_ntoa(address) << endl;
    }
}

// Reverse DNS Lookup: IP to Domain
void reverseLookup(string ip) {
    unsigned long address = inet_addr(ip.c_str());

    if (address == INADDR_NONE) {
        cout << "Invalid IP address\n";
        return;
    }

    hostent* host = gethostbyaddr(
        (const char*)&address,
        sizeof(address),
        AF_INET
    );

    if (host == NULL) {
        cout << "Hostname not found\n";
        return;
    }

    cout << "Domain Name: " << host->h_name << endl;
}

int main() {
    WSADATA wsa;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "Winsock initialization failed\n";
        return 1;
    }

    int choice;
    string input;

    while (true) {
        cout << "\n===== DNS LOOKUP =====\n";
        cout << "1. Domain to IP\n";
        cout << "2. IP to Domain\n";
        cout << "3. Exit\n";
        cout << "Enter choice: ";

        if (!(cin >> choice)) {
            cout << "Invalid input\n";
            break;
        }

        if (choice == 1) {
            cout << "Enter domain: ";
            cin >> input;

            forwardLookup(input);
        }
        else if (choice == 2) {
            cout << "Enter IP address: ";
            cin >> input;

            reverseLookup(input);
        }
        else if (choice == 3) {
            cout << "Exiting DNS Lookup...\n";
            break;
        }
        else {
            cout << "Invalid choice\n";
        }
    }

    WSACleanup();

    return 0;
}


/*
PRACTICAL 16 – DNS LOOKUP

1. Open PowerShell:
   cd D:\cn_exam_practical\12_th

2. Compile:
   g++ -std=c++14 16.cpp -o 16.exe -lws2_32

3. Execute:
   .\16.exe

4. Forward DNS Lookup (Choice 1):
   dns.google
   www.google.com

5. Reverse DNS Lookup (Choice 2):
   8.8.8.8  -> dns.google
   1.1.1.1  -> one.one.one.one

6. Invalid IP Test (Choice 2):
   999.999.999.999
   Expected: Invalid IP address.

7. Exit (Choice 3).

8. Verify using commands (Optional):
   nslookup dns.google
   nslookup 8.8.8.8
   nslookup www.google.com
   nslookup 1.1.1.1

Result: Forward and reverse DNS lookup were implemented
using C++ Winsock functions.
*/