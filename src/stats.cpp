// stats.cpp
// Topic Statistics: percentage of correct answers per topic and the weakest topic.

#include "features.h"
#include "input.h"

#include <iostream>
#include <iomanip>

using namespace std;

void showStats(const Module& m) {
    printLine();
    cout << "TOPIC STATISTICS: " << m.name << "\n";
    printLine();
    cout << left << setw(10) << "Week" << setw(36) << "Topic"
         << right << setw(7) << "Right" << setw(7) << "Total" << setw(6) << "%" << "\n";

    int weakest = -1;
    double weakestPercent = 101.0;
    int allCorrect = 0;
    int allAttempted = 0;

    for (int i = 0; i < m.topicCount; i++) {
        const Topic& t = m.topics[i];
        if (t.attempted == 0) {
            continue;                       // no answers yet: nothing to show
        }
        double percent = 100.0 * t.correct / t.attempted;

        string title = t.title;
        if (title.size() > 34) {
            title = title.substr(0, 31) + "...";
        }
        cout << left << setw(10) << t.week << setw(36) << title
             << right << setw(7) << t.correct << setw(7) << t.attempted
             << setw(5) << fixed << setprecision(0) << percent << "%\n";

        allCorrect += t.correct;
        allAttempted += t.attempted;
        if (percent < weakestPercent) {
            weakestPercent = percent;
            weakest = i;
        }
    }

    if (allAttempted == 0) {
        cout << "\nNo answers yet. Take a quiz to see your statistics.\n";
        return;
    }
    printLine();
    cout << "Overall: " << allCorrect << " / " << allAttempted << " ("
         << fixed << setprecision(0) << (100.0 * allCorrect / allAttempted) << "%)\n";
    cout << "Weakest topic: " << m.topics[weakest].title << " ("
         << weakestPercent << "%)\n";
    cout << "Tip: open it in Learn mode, then take a test on it.\n";
}
