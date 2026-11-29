// input.cpp
// Implementation of safe keyboard input (see input.h).

#include "input.h"

#include <iostream>
#include <sstream>
#include <cstdlib>

using namespace std;

// Removes spaces and tabs at the start and end of a string.
static string trim(const string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) {
        return "";
    }
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

// Reads one line. If the input stream is closed (Ctrl+D / Ctrl+Z),
// we stop the program, because there is nobody left to answer.
static string readRawLine() {
    string line;
    if (!getline(cin, line)) {
        cout << "\nInput closed. Exiting.\n";
        exit(0);
    }
    return trim(line);
}

int readInt(const string& prompt, int minValue, int maxValue) {
    while (true) {
        cout << prompt;
        string line = readRawLine();

        // stringstream checks that the line is exactly one whole number.
        stringstream ss(line);
        int value;
        char extra;
        if (line.empty() || !(ss >> value) || (ss >> extra)) {
            cout << "  Invalid input: please type a whole number.\n";
            continue;
        }
        if (value < minValue || value > maxValue) {
            cout << "  Out of range: choose a number from " << minValue
                 << " to " << maxValue << ".\n";
            continue;
        }
        return value;
    }
}

string readText(const string& prompt) {
    while (true) {
        cout << prompt;
        string line = readRawLine();
        if (line.empty()) {
            cout << "  This field cannot be empty.\n";
        } else if (line.find('|') != string::npos) {
            cout << "  The symbol '|' is not allowed (it is used in the data files).\n";
        } else {
            return line;
        }
    }
}

bool askYesNo(const string& prompt) {
    while (true) {
        cout << prompt << " (y/n): ";
        string line = readRawLine();
        if (line == "y" || line == "Y" || line == "yes" || line == "Yes") {
            return true;
        }
        if (line == "n" || line == "N" || line == "no" || line == "No") {
            return false;
        }
        cout << "  Please type y or n.\n";
    }
}

void waitForEnter() {
    cout << "\n[Press Enter to continue]";
    readRawLine();
}

void printLine() {
    cout << string(60, '=') << "\n";
}
