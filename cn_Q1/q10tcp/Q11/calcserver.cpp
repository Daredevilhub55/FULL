
#include <iostream>
#include <winsock2.h>
#include <string>
#include <sstream>
#include <cmath>

#pragma comment(lib, "ws2_32.lib")
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET serverSocket, clientSocket;
    sockaddr_in serverAddr, clientAddr;

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(6000);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(serverSocket, (sockaddr*)&serverAddr,
         sizeof(serverAddr));

    listen(serverSocket, 5);

    cout << "===== TCP CALCULATOR SERVER =====\n";
    cout << "Server waiting for client...\n";

    int clientSize = sizeof(clientAddr);
    clientSocket = accept(serverSocket,
        (sockaddr*)&clientAddr, &clientSize);

    cout << "Client connected successfully!\n";

    char buffer[1024];

    while (true) {
        string request;
        char ch;

        while (recv(clientSocket, &ch, 1, 0) > 0
               && ch != '\n') {
            request += ch;
        }

        if (request.empty())
            break;

        cout << "\nReceived: " << request << endl;

        stringstream ss(request);
        string operation;
        double a, b, result = 0;

        ss >> operation;

        if (operation == "ADD" ||
            operation == "SUB" ||
            operation == "MUL" ||
            operation == "DIV") {

            ss >> a >> b;

            if (operation == "ADD")
                result = a + b;
            else if (operation == "SUB")
                result = a - b;
            else if (operation == "MUL")
                result = a * b;
            else if (operation == "DIV") {
                if (b == 0) {
                    string msg = "ERROR: Division by zero\n";
                    send(clientSocket, msg.c_str(),
                         msg.size(), 0);
                    continue;
                }
                result = a / b;
            }
        }
        else if (operation == "SIN" ||
                 operation == "COS" ||
                 operation == "TAN") {

            ss >> a;

            double radians = a * 3.141592653589793 / 180.0;

            if (operation == "SIN")
                result = sin(radians);
            else if (operation == "COS")
                result = cos(radians);
            else if (operation == "TAN") {
                if (fabs(cos(radians)) < 1e-10) {
                    string msg = "ERROR: Undefined value\n";
                    send(clientSocket, msg.c_str(),
                         msg.size(), 0);
                    continue;
                }
                result = tan(radians);
            }
        }
        else if (operation == "EXIT") {
            string msg = "Goodbye!\n";
            send(clientSocket, msg.c_str(), msg.size(), 0);
            break;
        }
        else {
            string msg = "ERROR: Invalid operation\n";
            send(clientSocket, msg.c_str(), msg.size(), 0);
            continue;
        }

        string response = "Result: " + to_string(result) + "\n";

        send(clientSocket, response.c_str(),
             response.size(), 0);

        cout << response;
    }

    cout << "\nClient disconnected.\n";

    closesocket(clientSocket);
    closesocket(serverSocket);
    WSACleanup();

    return 0;
}
