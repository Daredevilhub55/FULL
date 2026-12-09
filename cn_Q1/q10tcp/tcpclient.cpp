
#include <iostream>
#include <fstream>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <cstdint>

using namespace std;

#pragma comment(lib, "ws2_32.lib")

bool sendAll(SOCKET s, const char* data, int len) {
    int sent = 0;
    while (sent < len) {
        int n = send(s, data + sent, len - sent, 0);
        if (n == SOCKET_ERROR || n == 0) return false;
        sent += n;
    }
    return true;
}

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

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(6000);

    cout << "===== TCP CLIENT =====\n";

    string serverIP;
    cout << "Enter server IP (127.0.0.1 for same laptop): ";
    cin >> serverIP;

    serverAddr.sin_addr.s_addr = inet_addr(serverIP.c_str());

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed! Check server and IP.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nConnected to server successfully!\n";

    // Exchange Hello messages
    string clientName;
    cout << "Enter your name: ";
    cin >> clientName;

    string hello = "HELLO|" + clientName + "\n";
    sendAll(clientSocket, hello.c_str(), (int)hello.size());

    string reply;
    if (!recvLine(clientSocket, reply)) {
        cout << "Server did not reply.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Server says: " << reply << endl;

    // Select file for transfer
    string filename;
    cout << "\nEnter file name to send: ";
    cin >> filename;

    ifstream input(filename.c_str(), ios::binary);

    if (!input) {
        cout << "Cannot open file!\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    input.seekg(0, ios::end);
    uint64_t fileSize = (uint64_t)input.tellg();
    input.seekg(0, ios::beg);

    // Extract simple filename
    size_t slash = filename.find_last_of("/\\");
    string simpleName = (slash == string::npos)
                        ? filename : filename.substr(slash + 1);

    // Send file header
    string header = "FILE|" + simpleName + "|" +
                    to_string(fileSize) + "\n";

    if (!sendAll(clientSocket, header.c_str(), (int)header.size())) {
        cout << "Failed to send file information.\n";
        input.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    string response;
    if (!recvLine(clientSocket, response) || response != "READY") {
        cout << "Server is not ready to receive the file.\n";
        input.close();
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "\nSending file: " << simpleName << endl;
    cout << "File size: " << fileSize << " bytes\n";

    char buffer[4096];
    bool success = true;

    while (input) {
        input.read(buffer, sizeof(buffer));
        streamsize count = input.gcount();

        if (count > 0) {
            if (!sendAll(clientSocket, buffer, (int)count)) {
                success = false;
                break;
            }
        }
    }

    input.close();

    if (!success) {
        cout << "File transfer failed.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "File data sent successfully!\n";

    // Wait for server confirmation
    if (recvLine(clientSocket, response) && response == "DONE") {
        cout << "Server confirmed file reception!\n";
    }
    else {
        cout << "Server confirmation not received.\n";
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
