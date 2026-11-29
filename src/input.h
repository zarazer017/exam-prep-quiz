// input.h
// Safe keyboard input: the program never crashes on letters, empty lines
// or numbers out of range. It explains the problem and asks again.

#ifndef INPUT_H
#define INPUT_H

#include <string>

// Reads a whole number between minValue and maxValue (inclusive).
int readInt(const std::string& prompt, int minValue, int maxValue);

// Reads a line of text that is not empty and has no '|' symbol
// ('|' separates the fields in our data files).
std::string readText(const std::string& prompt);

// Asks a yes/no question. Returns true for y/yes.
bool askYesNo(const std::string& prompt);

// Waits until the user presses Enter.
void waitForEnter();

// Prints a line of '=' characters as a separator.
void printLine();

#endif
