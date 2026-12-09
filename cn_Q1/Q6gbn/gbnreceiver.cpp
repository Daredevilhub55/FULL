
#include <iostream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdio>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main() {
    WSADATA wsa;
    SOCKET serverSocket;
    sockaddr_in serverAddr, clientAddr;
    int clientLen = sizeof(clientAddr);

    WSAStartup(MAKEWORD(2, 2), &wsa);

    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5001);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    bind(serverSocket, (sockaddr*)&serverAddr,
         sizeof(serverAddr));

    cout << "===== GO-BACK-N RECEIVER =====\n";
    cout << "Waiting for frames...\n\n";

    int expectedSeq = 0;
    bool droppedFrame2 = false;

    char buffer[1024];

    while (true) {
        int bytes = recvfrom(serverSocket, buffer,
            sizeof(buffer) - 1, 0,
            (sockaddr*)&clientAddr, &clientLen);

        if (bytes == SOCKET_ERROR)
            continue;

        buffer[bytes] = '\0';
        string message(buffer);

        if (message == "END") {
            cout << "\nTermination frame received.\n";

            string response = "ENDACK";
            sendto(serverSocket, response.c_str(),
                response.size(), 0,
                (sockaddr*)&clientAddr, clientLen);

            cout << "Termination acknowledged.\n";
            break;
        }

        if (message.find("DATA|") == 0) {
            size_t first = message.find('|');
            size_t second = message.find('|', first + 1);

            int seq = stoi(message.substr(
                first + 1, second - first - 1));

            string data = message.substr(second + 1);

            cout << "Received Frame: " << message << endl;

            // Simulate loss of frame 2 only once
            if (seq == 2 && !droppedFrame2) {
                droppedFrame2 = true;
                cout << "Frame 2 deliberately lost!\n";
                cout << "No ACK sent.\n\n";
                continue;
            }

            if (seq == expectedSeq) {
                cout << "Frame accepted: " << data << endl;
                expectedSeq++;
            }
            else {
                cout << "Out-of-order or duplicate frame discarded.\n";
            }

            // Send cumulative ACK
            int ack = expectedSeq - 1;
            string ackMessage = "ACK|" + to_string(ack);

            sendto(serverSocket, ackMessage.c_str(),
                ackMessage.size(), 0,
                (sockaddr*)&clientAddr, clientLen);

            cout << "Sending cumulative " << ackMessage << "\n\n";
        }
    }

    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
