// main.cpp
// Exam Prep Quiz: a console program that helps students prepare for exams.
// It explains topics, quizzes the student, remembers wrong answers and
// shows which topic is the weakest. Each subject (module) keeps its own
// list of topics, so the quiz follows what has been taught so far.
//
// Written with help from an AI assistant (Claude, by Anthropic);
// this is acknowledged in the report as the course rules require.

#include <iostream>
#include <cstdlib>
#include <ctime>
#ifdef _WIN32
#include <windows.h>
#endif

#include "models.h"
#include "input.h"
#include "file_io.h"
#include "features.h"

using namespace std;

// "static" keeps this large structure out of the small stack memory.
static Module currentModule;

// Lets the user choose a subject. Returns false if nothing can be loaded.
static bool openSubject(const string& dataDir) {
    Subject subjects[MAX_SUBJECTS];
    int count = 0;
    if (!loadSubjects(dataDir, subjects, count) || count == 0) {
        cout << "Error: no subjects found in " << dataDir << "/subjects.txt\n";
        return false;
    }

    printLine();
    cout << "Choose a subject:\n";
    for (int i = 0; i < count; i++) {
        cout << "  " << (i + 1) << ". " << subjects[i].name << "\n";
    }
    int choice = readInt("Subject number: ", 1, count);

    currentModule.name = subjects[choice - 1].name;
    currentModule.folder = subjects[choice - 1].folder;
    if (!loadModule(currentModule)) {
        cout << "Error: could not load the files of " << currentModule.name
             << " (" << currentModule.folder << ")\n";
        return false;
    }
    cout << "Loaded " << currentModule.name << ": " << currentModule.topicCount
         << " topics, " << currentModule.questionCount << " questions.\n";
    return true;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // show formulas (x₀, ½, π) correctly
    SetConsoleCP(CP_UTF8);
#endif
    srand((unsigned)time(0));   // different random order every run

    printLine();
    cout << "                DISCIPLINE\n";
    cout << "  Learn a topic, test yourself, fix your weak spots\n";
    printLine();

    string dataDir = findDataDir();
    if (dataDir.empty()) {
        cout << "Error: data folder not found. Run the program from the project folder.\n";
        return 1;
    }
    if (!openSubject(dataDir)) {
        return 1;
    }

    while (true) {
        printLine();
        cout << "MAIN MENU: " << currentModule.name << "\n";
        printLine();
        cout << "1. Learn a topic (explanation + test)\n"
             << "2. Take a quiz (all covered topics)\n"
             << "3. Mistake review\n"
             << "4. Topic statistics\n"
             << "5. Admin mode\n"
             << "6. Change subject\n"
             << "7. Final exam practice\n"
             << "0. Save and exit\n";
        int choice = readInt("Choose: ", 0, 7);

        switch (choice) {
            case 1: runLearn(currentModule); break;
            case 2: runQuiz(currentModule, -1); break;
            case 3: runReview(currentModule); break;
            case 4: showStats(currentModule); break;
            case 5: runAdmin(currentModule); break;
            case 6:
                saveModule(currentModule);
                if (!openSubject(dataDir)) {
                    return 1;
                }
                break;
            case 7: runFinal(currentModule); break;
            case 0:
                saveModule(currentModule);
                cout << "Progress saved. Good luck on your exam!\n";
                return 0;
        }
    }
}
