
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
#include <sys/select.h>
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

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(5000);
    receiver.sin_addr.s_addr = inet_addr("127.0.0.1");

    int seq = 0;
    int totalFrames;

    cout << "===== ONE BIT ARQ - SENDER =====\n";
    cout << "Enter number of frames: ";
    cin >> totalFrames;
    cin.ignore();

    for (int i = 0; i < totalFrames; i++) {

        string data;

        cout << "\nEnter data for frame " << i + 1 << ": ";
        getline(cin, data);

        string frame = "DATA|" + to_string(seq) + "|" + data;

        bool acknowledged = false;
        int attempts = 0;

        while (!acknowledged) {

            attempts++;

            cout << "\nSending Frame: " << frame;
            cout << "\nSequence Number: " << seq;
            cout << "\nTransmission Attempt: " << attempts << endl;

            sendto(sock, frame.c_str(), frame.size(), 0,
                   (sockaddr*)&receiver, sizeof(receiver));

            // Wait for ACK with a 3-second timeout
            fd_set readfds;
            FD_ZERO(&readfds);
            FD_SET(sock, &readfds);

            timeval timeout;
            timeout.tv_sec = 3;
            timeout.tv_usec = 0;

            int result = select(
                sock + 1, &readfds, NULL, NULL, &timeout
            );

            if (result > 0) {

                char buffer[1024] = {0};

                sockaddr_in from{};
#ifdef _WIN32
                int len = sizeof(from);
#else
                socklen_t len = sizeof(from);
#endif

                int bytes = recvfrom(
                    sock, buffer, sizeof(buffer) - 1, 0,
                    (sockaddr*)&from, &len
                );

                if (bytes > 0) {
                    buffer[bytes] = '\0';

                    string ack(buffer);

                    if (ack == "ACK|" + to_string(seq)) {
                        cout << "ACK " << seq
                             << " received successfully!\n";

                        acknowledged = true;
                    }
                    else {
                        cout << "Unexpected ACK received: "
                             << ack << endl;
                    }
                }
            }
            else {
                cout << "ACK not received! TIMEOUT...\n";
                cout << "Retransmitting frame...\n";
            }
        }

        // Alternate sequence number: 0 -> 1 -> 0
        seq = 1 - seq;
    }

    // Send termination frame
    string endFrame = "DATA|" + to_string(seq) + "|END";
    bool done = false;

    while (!done) {

        cout << "\nSending termination frame...\n";

        sendto(sock, endFrame.c_str(), endFrame.size(), 0,
               (sockaddr*)&receiver, sizeof(receiver));

        fd_set readfds;
        FD_ZERO(&readfds);
        FD_SET(sock, &readfds);

        timeval timeout;
        timeout.tv_sec = 3;
        timeout.tv_usec = 0;

        int result = select(sock + 1, &readfds, NULL, NULL, &timeout);

        if (result > 0) {

            char buffer[1024] = {0};

            sockaddr_in from{};
#ifdef _WIN32
            int len = sizeof(from);
#else
            socklen_t len = sizeof(from);
#endif

            int bytes = recvfrom(
                sock, buffer, sizeof(buffer) - 1, 0,
                (sockaddr*)&from, &len
            );

            if (bytes > 0) {
                buffer[bytes] = '\0';

                if (string(buffer) == "ACK|" + to_string(seq)) {
                    cout << "Termination acknowledged!\n";
                    done = true;
                }
            }
        }
        else {
            cout << "Termination ACK timeout. Retrying...\n";
        }
    }

    cout << "\nAll frames transmitted successfully!\n";

    CLOSE_SOCKET(sock);

#ifdef _WIN32
    WSACleanup();
#endif

    return 0;
}
