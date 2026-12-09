
#include <iostream>
#include <winsock2.h>
#include <string>
#include <fstream>
#include <cstdint>
#include <limits>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

bool sendAll(SOCKET sock, const char* data, int length) {
    int total = 0;

    while (total < length) {
        int sent = send(sock, data + total, length - total, 0);

        if (sent == SOCKET_ERROR || sent == 0)
            return false;

        total += sent;
    }

    return true;
}

bool recvAll(SOCKET sock, char* data, int length) {
    int total = 0;

    while (total < length) {
        int received = recv(sock, data + total,
                            length - total, 0);

        if (received <= 0)
            return false;

        total += received;
    }

    return true;
}

int main() {

    WSADATA wsa;
    SOCKET clientSocket;
    sockaddr_in serverAddr;

    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        cout << "WSAStartup failed!" << endl;
        return 1;
    }

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed!" << endl;
        WSACleanup();
        return 1;
    }

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(7000);

    string serverIP;

    cout << "===== TCP FILE TRANSFER CLIENT =====" << endl;
    cout << "Enter server IP (127.0.0.1 for same laptop): ";
    cin >> serverIP;

    // Updated IP conversion using inet_addr()
    serverAddr.sin_addr.s_addr = inet_addr(serverIP.c_str());

    if (serverAddr.sin_addr.s_addr == INADDR_NONE) {
        cout << "Invalid IP address!" << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    if (connect(clientSocket,
                (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {

        cout << "Connection failed! Check server and IP." << endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to server successfully!" << endl;

    string fileName;

    cout << "\nEnter audio/video file name to send: ";
    cin >> fileName;

    ifstream file(fileName, ios::binary | ios::ate);

    if (!file.is_open()) {
        cout << "File not found!" << endl;

        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    streamoff fileSize = file.tellg();

    if (fileSize < 0 ||
        static_cast<uint64_t>(fileSize) >
        numeric_limits<uint32_t>::max()) {

        cout << "File is too large!" << endl;

        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    file.seekg(0, ios::beg);

    cout << "\nSending file: " << fileName << endl;
    cout << "File size: " << fileSize << " bytes" << endl;

    // Send filename length
    uint32_t nameLength = static_cast<uint32_t>(fileName.size());
    uint32_t netNameLength = htonl(nameLength);

    if (!sendAll(clientSocket,
                 (char*)&netNameLength,
                 sizeof(netNameLength))) {

        cout << "Filename length sending failed!" << endl;
        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send filename
    if (!sendAll(clientSocket,
                 fileName.c_str(),
                 static_cast<int>(nameLength))) {

        cout << "Filename sending failed!" << endl;
        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send file size
    uint32_t netFileSize = htonl(static_cast<uint32_t>(fileSize));

    if (!sendAll(clientSocket,
                 (char*)&netFileSize,
                 sizeof(netFileSize))) {

        cout << "File size sending failed!" << endl;
        file.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    // Send file data in chunks
    char buffer[4096];

    while (file) {

        file.read(buffer, sizeof(buffer));

        streamsize bytesRead = file.gcount();

        if (bytesRead > 0) {

            if (!sendAll(clientSocket,
                         buffer,
                         static_cast<int>(bytesRead))) {

                cout << "File transfer failed!" << endl;

                file.close();
                closesocket(clientSocket);
                WSACleanup();
                return 1;
            }
        }
    }

    file.close();

    cout << "\nFile data sent successfully!" << endl;

    // Wait for server confirmation
    char response[5] = {0};

    if (recvAll(clientSocket, response, 4) &&
        string(response, 4) == "DONE") {

        cout << "Server confirmed file reception!" << endl;
    }
    else {
        cout << "Server confirmation not received!" << endl;
    }

    closesocket(clientSocket);
    WSACleanup();

    cout << "\nFile transfer completed!" << endl;

    return 0;
}
