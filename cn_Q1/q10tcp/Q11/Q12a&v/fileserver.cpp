
#include <iostream>
#include <fstream>
#include <winsock2.h>
#include <string>
#include <cstdint>
#include <algorithm>

#pragma comment(lib, "ws2_32.lib")
using namespace std;

bool recvAll(SOCKET s, char* data, int size) {
    int received = 0;
    while (received < size) {
        int n = recv(s, data + received, size - received, 0);
        if (n <= 0) return false;
        received += n;
    }
    return true;
}

bool sendAll(SOCKET s, const char* data, int size) {
    int sent = 0;
    while (sent < size) {
        int n = send(s, data + sent, size - sent, 0);
        if (n <= 0) return false;
        sent += n;
    }
    return true;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(7000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr,
         sizeof(serverAddr));

    listen(serverSocket, 5);

    cout << "===== TCP FILE SERVER =====\n";
    cout << "Waiting for client on port 7000...\n";

    SOCKET clientSocket = accept(serverSocket, NULL, NULL);

    cout << "Client connected successfully!\n";

    uint32_t nameLen;
    uint32_t fileSize;

    if (!recvAll(clientSocket, (char*)&nameLen, 4)) return 1;
    nameLen = ntohl(nameLen);

    if (nameLen == 0 || nameLen > 255) return 1;

    string filename(nameLen, '\0');

    if (!recvAll(clientSocket, &filename[0], nameLen)) return 1;

    // Remove any directory path from the filename
    size_t pos = filename.find_last_of("/\\");
    if (pos != string::npos)
        filename = filename.substr(pos + 1);

    if (!recvAll(clientSocket, (char*)&fileSize, 4)) return 1;
    fileSize = ntohl(fileSize);

    cout << "Receiving file: " << filename << endl;
    cout << "File size: " << fileSize << " bytes\n";

    ofstream output("received_" + filename, ios::binary);

    if (!output) {
        cout << "Cannot create output file!\n";
        return 1;
    }

    char buffer[4096];
    uint32_t remaining = fileSize;

    while (remaining > 0) {
        int chunk = min(remaining, (uint32_t)sizeof(buffer));

        if (!recvAll(clientSocket, buffer, chunk)) {
            cout << "File reception failed!\n";
            return 1;
        }

        output.write(buffer, chunk);
        remaining -= chunk;
    }

    output.close();

    sendAll(clientSocket, "DONE", 4);

    cout << "File received successfully!\n";
    cout << "Saved as: received_" << filename << endl;

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
