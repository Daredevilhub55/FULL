
#include <iostream>
#include <string>
#include <cstring>
#include <cstdlib>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

using namespace std;

#ifdef _WIN32
#define CLOSE_SOCKET closesocket
#else
#define CLOSE_SOCKET close
#endif

int main() {

#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    int sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (sock < 0) {
        cout << "Socket creation failed!\n";
        return 1;
    }

    sockaddr_in server{}, client{};

    server.sin_family = AF_INET;
    server.sin_port = htons(5000);
    server.sin_addr.s_addr = INADDR_ANY;

    if (bind(sock, (sockaddr*)&server, sizeof(server)) < 0) {
        cout << "Bind failed! Port may already be in use.\n";
        CLOSE_SOCKET(sock);
#ifdef _WIN32
        WSACleanup();
#endif
        return 1;
    }

    cout << "===== ONE BIT ARQ - RECEIVER =====\n";
    cout << "Waiting for frames...\n";

    int expectedSeq = 0;
    bool dropFirst = true;
    bool running = true;

    while (running) {

        char buffer[1024] = {0};

        sockaddr_in clientAddr{};

#ifdef _WIN32
        int len = sizeof(clientAddr);
#else
        socklen_t len = sizeof(clientAddr);
#endif

        int bytes = recvfrom(
            sock, buffer, sizeof(buffer) - 1, 0,
            (sockaddr*)&clientAddr, &len
        );

        if (bytes <= 0)
            continue;

        buffer[bytes] = '\0';

        string frame(buffer);

        cout << "\nFrame received: " << frame << endl;

        // Parse DATA|sequence|payload
        size_t first = frame.find('|');
        size_t second = frame.find('|', first + 1);

        if (first == string::npos ||
            second == string::npos) {
            cout << "Invalid frame!\n";
            continue;
        }

        int seq = stoi(frame.substr(first + 1,
                                    second - first - 1));

        string data = frame.substr(second + 1);

        // Simulate first frame loss
        if (dropFirst) {
            cout << "Simulating frame loss!\n";
            cout << "Frame discarded. No ACK sent.\n";
            dropFirst = false;
            continue;
        }

        if (seq == expectedSeq) {

            if (data == "END") {
                cout << "Termination frame received.\n";
                running = false;
            }
            else {
                cout << "New frame accepted.\n";
                cout << "Received Data: " << data << endl;
                cout << "Sequence Number: " << seq << endl;
            }

            expectedSeq = 1 - expectedSeq;
        }
        else {
            cout << "Duplicate frame detected!\n";
            cout << "Discarding duplicate data.\n";
        }

        // Send ACK for accepted or duplicate frame
        string ack = "ACK|" + to_string(seq);

        sendto(sock, ack.c_str(), ack.size(), 0,
               (sockaddr*)&clientAddr, len);

        cout << "Sending " << ack << endl;
    }

    cout << "\nAll frames received successfully!\n";

    CLOSE_SOCKET(sock);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}
