
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
using namespace std;

void drawGraph(string title, string data, vector<int> levels)
{
    int n = data.length();
    int width = n * 4 + 1;

    vector<string> graph(3, string(width, ' '));

    // Draw horizontal voltage lines
    for (int i = 0; i < n; i++)
    {
        int row = 1 - levels[i];

        for (int j = i * 4; j <= (i + 1) * 4; j++)
        {
            graph[row][j] = '-';
        }
    }

    // Draw vertical transitions
    for (int i = 1; i < n; i++)
    {
        int x = i * 4;

        int previousRow = 1 - levels[i - 1];
        int currentRow = 1 - levels[i];

        if (previousRow != currentRow)
        {
            int start = min(previousRow, currentRow);
            int end = max(previousRow, currentRow);

            for (int j = start; j <= end; j++)
            {
                graph[j][x] = '|';
            }
        }
    }

    // Display waveform
    cout << "\n" << title << "\n\n";

    cout << "+V  " << graph[0] << endl;
    cout << " 0  " << graph[1] << endl;
    cout << "-V  " << graph[2] << endl;

    // Display binary bits
    cout << "    ";
    for (int i = 0; i < n; i++)
        cout << data[i] << "   ";

    // Display bit positions
    cout << "\n    ";
    for (int i = 0; i < n; i++)
        cout << i << "   ";

    cout << "\n\n    Time --->\n";
}

void printLevels(string title, vector<int> levels)
{
    cout << "\n" << title << ": ";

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

    vector<int> unipolar, polar;

    // Encoding process
    for (char bit : data)
    {
        if (bit == '1')
        {
            unipolar.push_back(1);
            polar.push_back(1);
        }
        else
        {
            unipolar.push_back(0);
            polar.push_back(-1);
        }
    }

    cout << "\nInput Binary Data: " << data << endl;

    // Unipolar NRZ
    printLevels("Unipolar NRZ Voltage", unipolar);

    drawGraph("1. UNIPOLAR NRZ WAVEFORM",
              data, unipolar);

    // Polar NRZ
    printLevels("Polar NRZ Voltage", polar);

    drawGraph("2. POLAR NRZ WAVEFORM",
              data, polar);

    return 0;
}
