// learn.cpp
// Learn a topic: read a short explanation page by page, then take a test on it.

#include "features.h"
#include "input.h"
#include "module_utils.h"
#include "file_io.h"

#include <iostream>
#include <string>

using namespace std;

const int MAX_PAGES = 30;

void runLearn(Module& m) {
    printLine();
    cout << "LEARN A TOPIC\n";
    printLine();
    int t = chooseTopic(m, true);      // only topics that are already taught
    if (t == -1) {
        return;
    }
    const Topic& topic = m.topics[t];

    string pages[MAX_PAGES];
    int pageCount = loadExplanation(m, topic.id, pages, MAX_PAGES);
    if (pageCount == 0) {
        cout << "There is no explanation for this topic yet.\n";
    } else {
        for (int p = 0; p < pageCount; p++) {
            printLine();
            cout << topic.title << "   (page " << (p + 1) << " of " << pageCount << ")\n";
            printLine();
            cout << pages[p];
            waitForEnter();
        }
    }

    if (countQuestions(m, topic.id) == 0) {
        cout << "No test questions for this topic yet.\n";
        return;
    }
    if (askYesNo("Do you want to take a test on this topic now?")) {
        runQuiz(m, t);
    }
}
