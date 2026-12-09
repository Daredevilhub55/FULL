
#include <iostream>
#include <vector>
#include <string>
using namespace std;

// Draw waveform in digital signal format
void drawGraph(string title, string data, vector<int> levels)
{
    int n = levels.size();
    int width = n * 6 + 1;

    // Three voltage rows: +V, 0, -V
    string graph[3];

    for (int i = 0; i < 3; i++)
        graph[i] = string(width, ' ');

    // Convert voltage into row number
    auto getRow = [](int level)
    {
        if (level == 1) return 0;
        if (level == 0) return 1;
        return 2;
    };

    // Draw horizontal signal levels
    for (int i = 0; i < n; i++)
    {
        int row = getRow(levels[i]);
        int start = i * 6;

        for (int j = 1; j <= 5; j++)
            graph[row][start + j] = '-';
    }

    // Draw vertical transitions
    for (int i = 0; i < n; i++)
    {
        int current = getRow(levels[i]);

        int previous;

        if (i == 0)
            previous = 1;  // Start from zero level
        else
            previous = getRow(levels[i - 1]);

        if (current != previous)
        {
            int start = min(current, previous);
            int end = max(current, previous);

            for (int r = start; r <= end; r++)
                graph[r][i * 6] = '|';
        }
    }

    cout << "\n\n" << title << "\n\n";

    // Display waveform
    cout << "+V | " << graph[0] << endl;
    cout << " 0 | " << graph[1] << endl;
    cout << "-V | " << graph[2] << endl;

    // Draw time axis
    cout << "    +";
    for (int i = 0; i < width; i++)
        cout << "-";

    cout << "> Time\n";

    // Display original binary data
    cout << "     ";

    for (int i = 0; i < data.size(); i++)
    {
        cout << string(3, ' ') << data[i]
             << string(8, ' ');
    }

    cout << "\n";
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

    vector<int> manchester;
    vector<int> differential;

    // Initial voltage for Differential Manchester
    int previous = 1;

    for (char bit : data)
    {
        // Manchester Encoding
        // 0 = High to Low
        // 1 = Low to High

        if (bit == '0')
        {
            manchester.push_back(1);
            manchester.push_back(-1);
        }
        else
        {
            manchester.push_back(-1);
            manchester.push_back(1);
        }

        // Differential Manchester Encoding
        // 0 = Transition at beginning
        // 1 = No transition at beginning
        // Always transition in middle

        if (bit == '0')
            previous *= -1;

        differential.push_back(previous);

        previous *= -1;

        differential.push_back(previous);
    }

    cout << "\nInput Binary Data: " << data << endl;

    // Manchester waveform
    drawGraph("1. MANCHESTER ENCODING",
              data, manchester);

    // Differential Manchester waveform
    drawGraph("2. DIFFERENTIAL MANCHESTER ENCODING",
              data, differential);

    return 0;
}
