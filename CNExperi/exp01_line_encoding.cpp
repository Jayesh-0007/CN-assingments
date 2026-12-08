// Experiment 1: Line Encoding Schemes with ASCII Waveform Graphs
// Unipolar NRZ, Polar NRZ-L, Polar NRZ-I, Bipolar AMI, Manchester, Differential Manchester
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

void drawWave(const string& title, const string& bits, const vector<int>& levels) {
    cout << "\n--- " << title << " ---\n";
    cout << "Bits:  ";
    for (size_t i = 0; i < bits.size(); i++)
        cout << "   " << bits[i] << "    ";
    cout << "\n";

    int rows[3] = {1, 0, -1};
    const char* labels[3] = {"+1 | ", " 0 | ", "-1 | "};

    for (int r = 0; r < 3; r++) {
        int rowVal = rows[r];
        cout << labels[r];
        for (size_t k = 0; k < levels.size(); k++) {
            int cur = levels[k];
            if (k > 0) {
                int prev = levels[k - 1];
                if (prev != cur && rowVal >= min(prev, cur) && rowVal <= max(prev, cur))
                    cout << "|";
                else if (prev == cur && cur == rowVal)
                    cout << "-";
                else
                    cout << " ";
            }
            cout << (cur == rowVal ? "---" : "   ");
        }
        cout << "\n";
    }
}

int main() {
    string bits;
    cout << "Enter binary data (e.g., 1011001): ";
    cin >> bits;

    vector<int> unipolar, nrzL, nrzI, ami, manch, diffManch;

    int nrzILevel = 1;
    int lastOne = -1;
    int diffLevel = 1;

    for (size_t i = 0; i < bits.size(); i++) {
        int b = bits[i] - '0';

        // 1a. Unipolar NRZ: 1 -> +1, 0 -> 0
        int u = (b == 1) ? 1 : 0;
        unipolar.push_back(u); unipolar.push_back(u);

        // 1a/b. Polar NRZ-L: 1 -> +1, 0 -> -1
        int nl = (b == 1) ? 1 : -1;
        nrzL.push_back(nl); nrzL.push_back(nl);

        // 1b. Polar NRZ-I: 1 -> invert, 0 -> no change
        if (b == 1) nrzILevel = -nrzILevel;
        nrzI.push_back(nrzILevel); nrzI.push_back(nrzILevel);

        // 1b. Bipolar AMI: 0 -> 0, 1 -> alternating +1 / -1
        int a = 0;
        if (b == 1) { lastOne = -lastOne; a = lastOne; }
        ami.push_back(a); ami.push_back(a);

        // 1c. Manchester (IEEE 802.3): 0 -> +1,-1 | 1 -> -1,+1
        if (b == 0) { manch.push_back(1); manch.push_back(-1); }
        else        { manch.push_back(-1); manch.push_back(1); }

        // 1c. Differential Manchester: 0 -> transition at start, 1 -> no transition at start
        if (b == 0) diffLevel = -diffLevel;
        diffManch.push_back(diffLevel);
        diffLevel = -diffLevel; // mid-bit transition
        diffManch.push_back(diffLevel);
    }

    drawWave("1. Unipolar NRZ", bits, unipolar);
    drawWave("2. Polar NRZ-L", bits, nrzL);
    drawWave("3. Polar NRZ-I (Inverted)", bits, nrzI);
    drawWave("4. Bipolar AMI", bits, ami);
    drawWave("5. Manchester", bits, manch);
    drawWave("6. Differential Manchester", bits, diffManch);

    return 0;
}
