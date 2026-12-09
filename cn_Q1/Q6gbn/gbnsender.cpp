
#include <iostream>
#include <string>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

int main() {
    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in receiverAddr;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    clientSocket = socket(AF_INET, SOCK_DGRAM, 0);

    receiverAddr.sin_family = AF_INET;
    receiverAddr.sin_port = htons(5001);
    receiverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    // Timeout of 2 seconds
    DWORD timeout = 2000;
    setsockopt(clientSocket, SOL_SOCKET, SO_RCVTIMEO,
        (char*)&timeout, sizeof(timeout));

    int totalFrames, windowSize;

    cout << "===== GO-BACK-N SENDER =====\n";

    cout << "Enter number of frames: ";
    cin >> totalFrames;

    cout << "Enter window size: ";
    cin >> windowSize;

    if (totalFrames <= 0 || windowSize <= 0) {
        cout << "Invalid input!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    vector<string> data(totalFrames);

    for (int i = 0; i < totalFrames; i++) {
        cout << "Enter data for frame " << i << ": ";
        cin >> data[i];
    }

    int base = 0;
    int nextSeq = 0;
    char buffer[1024];

    cout << "\n--- TRANSMISSION STARTED ---\n";

    while (base < totalFrames) {

        // Send frames within the sliding window
        while (nextSeq < totalFrames &&
               nextSeq < base + windowSize) {

            string packet = "DATA|" +
                to_string(nextSeq) + "|" + data[nextSeq];

            sendto(clientSocket, packet.c_str(),
                packet.size(), 0,
                (sockaddr*)&receiverAddr,
                sizeof(receiverAddr));

            cout << "\nSending: " << packet << endl;

            nextSeq++;
        }

        // Wait for cumulative ACK
        sockaddr_in fromAddr;
        int fromLen = sizeof(fromAddr);

        int bytes = recvfrom(clientSocket, buffer,
            sizeof(buffer) - 1, 0,
            (sockaddr*)&fromAddr, &fromLen);

        if (bytes == SOCKET_ERROR) {
            cout << "\nTIMEOUT! No ACK received.\n";
            cout << "Go-Back-N: Retransmitting outstanding frames...\n";

            for (int i = base; i < nextSeq; i++) {
                string packet = "DATA|" +
                    to_string(i) + "|" + data[i];

                sendto(clientSocket, packet.c_str(),
                    packet.size(), 0,
                    (sockaddr*)&receiverAddr,
                    sizeof(receiverAddr));

                cout << "Retransmitting: " << packet << endl;
            }

            continue;
        }

        buffer[bytes] = '\0';
        string response(buffer);

        if (response.find("ACK|") == 0) {
            int ack = stoi(response.substr(4));

            cout << "\nReceived cumulative ACK: "
                 << ack << endl;

            if (ack >= base && ack < nextSeq) {
                base = ack + 1;
                cout << "Sliding window moved. Base = "
                     << base << endl;
            }
            else {
                cout << "Duplicate or invalid ACK ignored.\n";
            }
        }
    }

    cout << "\nAll frames acknowledged successfully!\n";

    // Send termination message
    string endMessage = "END";

    for (int attempt = 1; attempt <= 3; attempt++) {
        sendto(clientSocket, endMessage.c_str(),
            endMessage.size(), 0,
            (sockaddr*)&receiverAddr,
            sizeof(receiverAddr));

        int bytes = recvfrom(clientSocket, buffer,
            sizeof(buffer) - 1, 0,
            nullptr, nullptr);

        if (bytes != SOCKET_ERROR) {
            buffer[bytes] = '\0';

            if (string(buffer) == "ENDACK") {
                cout << "Termination acknowledged!\n";
                break;
            }
        }
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
