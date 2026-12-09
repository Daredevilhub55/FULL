
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
using namespace std;

// Function to draw digital waveform
void drawGraph(string title, string data, vector<int> levels)
{
    int n = data.length();
    int cellWidth = 6;
    int width = n * cellWidth + 1;

    // Three voltage rows: +V, 0, -V
    string graph[3];

    for (int i = 0; i < 3; i++)
        graph[i] = string(width, ' ');

    // Convert voltage into row index
    auto getRow = [](int level)
    {
        if (level == 1) return 0;
        if (level == 0) return 1;
        return 2;
    };

    // Draw horizontal voltage levels
    for (int i = 0; i < n; i++)
    {
        int row = getRow(levels[i]);
        int start = i * cellWidth;

        for (int j = 1; j < cellWidth; j++)
            graph[row][start + j] = '-';
    }

    // Draw vertical transitions
    for (int i = 1; i < n; i++)
    {
        if (levels[i] != levels[i - 1])
        {
            int previousRow = getRow(levels[i - 1]);
            int currentRow = getRow(levels[i]);

            int start = min(previousRow, currentRow);
            int end = max(previousRow, currentRow);

            int position = i * cellWidth;

            for (int r = start; r <= end; r++)
                graph[r][position] = '|';
        }
    }

    cout << "\n\n" << title << "\n\n";

    // Print waveform
    cout << "+V | " << graph[0] << endl;
    cout << " 0 | " << graph[1] << endl;
    cout << "-V | " << graph[2] << endl;

    // Draw time axis
    cout << "    +";
    for (int i = 0; i < width; i++)
        cout << "-";

    cout << "> Time" << endl;

    // Display binary data
    cout << "     ";

    for (char bit : data)
        cout << "  " << bit << "    ";

    cout << endl;
}

// Function to print voltage levels
void printLevels(string title, vector<int> levels)
{
    cout << title << ": ";

    for (int level : levels)
    {
        if (level == 1)
            cout << "+V ";
        else if (level == -1)
            cout << "-V ";
        else
            cout << "0 ";
    }

    cout << endl;
}

int main()
{
    string data;

    cout << "Enter binary data: ";
    cin >> data;

    // Validate binary input
    for (char bit : data)
    {
        if (bit != '0' && bit != '1')
        {
            cout << "Invalid input! Enter only 0 and 1.\n";
            return 0;
        }
    }

    vector<int> nrz, nrzi, bipolar;

    int lastNRZI = -1;
    int lastBipolar = -1;

    for (char bit : data)
    {
        // NRZ-L: 1 = +V, 0 = -V
        if (bit == '1')
            nrz.push_back(1);
        else
            nrz.push_back(-1);

        // NRZ-I: 1 causes transition, 0 no transition
        if (bit == '1')
            lastNRZI *= -1;

        nrzi.push_back(lastNRZI);

        // Bipolar AMI: 1 alternates +V and -V, 0 = 0
        if (bit == '1')
        {
            lastBipolar *= -1;
            bipolar.push_back(lastBipolar);
        }
        else
        {
            bipolar.push_back(0);
        }
    }

    cout << "\nInput Data: " << data << endl;

    // NRZ-L
    printLevels("\nNRZ-L Voltage", nrz);
    drawGraph("1. NRZ-L WAVEFORM", data, nrz);

    // NRZ-I
    printLevels("\nNRZ-I Voltage", nrzi);
    drawGraph("2. NRZ-I WAVEFORM", data, nrzi);

    // Bipolar AMI
    printLevels("\nBipolar AMI Voltage", bipolar);
    drawGraph("3. BIPOLAR AMI WAVEFORM", data, bipolar);

    return 0;
}
