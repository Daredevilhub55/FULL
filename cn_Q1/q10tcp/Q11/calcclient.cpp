
#include <iostream>
#include <winsock2.h>
#include <string>
#include <limits>

#pragma comment(lib, "ws2_32.lib")
using namespace std;

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET clientSocket;
    sockaddr_in serverAddr;

    clientSocket = socket(AF_INET, SOCK_STREAM, 0);

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(6000);
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");

    cout << "===== TCP CALCULATOR CLIENT =====\n";

    if (connect(clientSocket, (sockaddr*)&serverAddr,
                sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed! Start the server first.\n";
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }

    cout << "Connected to server successfully!\n";

    while (true) {
        cout << "\n===== CALCULATOR MENU =====\n";
        cout << "1. Addition\n";
        cout << "2. Subtraction\n";
        cout << "3. Multiplication\n";
        cout << "4. Division\n";
        cout << "5. Sin\n";
        cout << "6. Cos\n";
        cout << "7. Tan\n";
        cout << "8. Exit\n";

        int choice;
        cout << "\nEnter your choice: ";
        cin >> choice;

        string request;
        double a, b;

        switch (choice) {
            case 1:
                cout << "Enter two numbers: ";
                cin >> a >> b;
                request = "ADD " + to_string(a) +
                          " " + to_string(b);
                break;

            case 2:
                cout << "Enter two numbers: ";
                cin >> a >> b;
                request = "SUB " + to_string(a) +
                          " " + to_string(b);
                break;

            case 3:
                cout << "Enter two numbers: ";
                cin >> a >> b;
                request = "MUL " + to_string(a) +
                          " " + to_string(b);
                break;

            case 4:
                cout << "Enter two numbers: ";
                cin >> a >> b;
                request = "DIV " + to_string(a) +
                          " " + to_string(b);
                break;

            case 5:
                cout << "Enter angle in degrees: ";
                cin >> a;
                request = "SIN " + to_string(a);
                break;

            case 6:
                cout << "Enter angle in degrees: ";
                cin >> a;
                request = "COS " + to_string(a);
                break;

            case 7:
                cout << "Enter angle in degrees: ";
                cin >> a;
                request = "TAN " + to_string(a);
                break;

            case 8:
                request = "EXIT";
                break;

            default:
                cout << "Invalid choice! Try again.\n";
                continue;
        }

        request += "\n";

        send(clientSocket, request.c_str(),
             request.size(), 0);

        string response;
        char ch;

        while (recv(clientSocket, &ch, 1, 0) > 0
               && ch != '\n') {
            response += ch;
        }

        cout << "\nServer Response: " << response << endl;

        if (choice == 8)
            break;
    }

    closesocket(clientSocket);
    WSACleanup();

    return 0;
}
