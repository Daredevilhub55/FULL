
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

// Send all bytes reliably
bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n == SOCKET_ERROR || n == 0) return false;
        sent += n;
    }
    return true;
}

// Receive one line ending in newline
bool recvLine(SOCKET s, string& line) {
    line.clear();
    char ch;
    while (true) {
        int n = recv(s, &ch, 1, 0);
        if (n <= 0) return false;
        if (ch == '\n') return true;
        line += ch;
    }
}

// Receive an exact number of bytes
bool recvAll(SOCKET s, char* data, int len) {
    int received = 0;
    while (received < len) {
        int n = recv(s, data + received, len - received, 0);
        if (n <= 0) return false;
        received += n;
    }
    return true;
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(6000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    if (bind(serverSocket, (sockaddr*)&serverAddr,
             sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    listen(serverSocket, 5);

    cout << "===== TCP SERVER =====\n";
    cout << "Enter your name: ";
    string serverName;
    getline(cin, serverName);

    cout << "Server waiting for client on port 6000...\n";

    sockaddr_in clientAddr{};
    int clientLen = sizeof(clientAddr);

    SOCKET clientSocket = accept(serverSocket,
        (sockaddr*)&clientAddr, &clientLen);

    if (clientSocket == INVALID_SOCKET) {
        cout << "Connection failed!\n";
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nClient connected successfully!\n";

    // Receive client's Hello
    string message;
    if (!recvLine(clientSocket, message)) {
        cout << "Failed to receive Hello.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    cout << "Client says: " << message << endl;

    // Send Hello to client
    string reply = "HELLO|" + serverName + "\n";
    sendAll(clientSocket, reply.c_str(), (int)reply.size());

    cout << "Hello message sent to client!\n";

    // Receive file information
    string header;
    if (!recvLine(clientSocket, header)) {
        cout << "File header not received.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    if (header.find("FILE|") != 0) {
        cout << "Invalid file request.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    size_t separator = header.find('|', 5);

    if (separator == string::npos) {
        cout << "Invalid file header.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string filename = header.substr(5, separator - 5);
    uint64_t fileSize = stoull(header.substr(separator + 1));

    // Remove any directory information from filename
    size_t slash = filename.find_last_of("/\\");
    if (slash != string::npos)
        filename = filename.substr(slash + 1);

    if (filename.empty() || filename == "." || filename == "..") {
        cout << "Invalid filename.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    string outputName = "received_" + filename;

    cout << "\nFile requested: " << filename << endl;
    cout << "File size: " << fileSize << " bytes\n";

    string ready = "READY\n";
    sendAll(clientSocket, ready.c_str(), (int)ready.size());

    // Receive and save file
    ofstream output(outputName.c_str(), ios::binary);

    if (!output) {
        cout << "Cannot create output file.\n";
        closesocket(clientSocket);
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    char buffer[4096];
    uint64_t remaining = fileSize;
    bool success = true;

    while (remaining > 0) {
        int chunk = (remaining > sizeof(buffer))
                    ? sizeof(buffer) : (int)remaining;

        if (!recvAll(clientSocket, buffer, chunk)) {
            success = false;
            break;
        }

        output.write(buffer, chunk);
        if (!output) {
            success = false;
            break;
        }

        remaining -= chunk;
    }

    output.close();

    if (success && remaining == 0) {
        cout << "\nFile received successfully!\n";
        cout << "Saved as: " << outputName << endl;

        string done = "DONE\n";
        sendAll(clientSocket, done.c_str(), (int)done.size());
    }
    else {
        cout << "File transfer failed or was incomplete.\n";
    }

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
