
#include<iostream>
#include<cmath>

using namespace std;

int main() {
    string message, generator, received;

    cout<<"Enter Message bit: ";
    cin>> message;

    cout<<"Enter Generato: ";
    cin>> generator;

    int m = message.length();
    int g = generator.length();

    string temp = message;
    for(int i=0; i< g-1; i++){
        temp +='0';
    }

    for(int i = 0; i <= temp.length() - g; i++)
    {
        if(temp[i] == '1')
        {
            for(int j = 0; j < g; j++)
            {
                if(temp[i + j] == generator[j])
                    temp[i + j] = '0';
                else
                    temp[i + j] = '1';
            }
        }
    }
    string remainder = temp.substr(temp.length() - (g-1));
    cout << "\nCRC Remainder: " << remainder << endl;

    string codeword = message + remainder;

    cout << "Transmitted Codeword: " << codeword << endl;

    cout << "\nEnter received codeword: ";
    cin >> received;


    string check = received;

    for(int i = 0; i <= check.length() - g; i++)
    {
        if(check[i] == '1')
        {
            for(int j = 0; j < g; j++)
            {
                if(check[i + j] == generator[j])
                    check[i + j] = '0';
                else
                    check[i + j] = '1';
            }
        }
    }
     string finalRemainder =
        check.substr(check.length() - (g - 1));

    cout << "Final Remainder: " << finalRemainder << endl;

    bool error = false;

    for(char bit : finalRemainder)
    {
        if(bit == '1')
        {
            error = true;
            break;
        }
    }

    if(error)
        cout << "Error Detected!" << endl;
    else
        cout << "No Error Detected!" << endl;

    return 0;
}