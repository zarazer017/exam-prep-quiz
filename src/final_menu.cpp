// final_menu.cpp
// Console version of the Final Exam practice: choose a problem set and a
// problem (or a random one), solve it on paper, then look at the hint,
// the worked solution and the answer, and mark it "Got it" or "Not yet".
//
// Written with help from an AI assistant (Claude, by Anthropic).

#include "features.h"
#include "final.h"
#include "input.h"

#include <iostream>

using namespace std;

// "static": the problem texts are big, keep them off the stack.
static FinalExam exam;

// Shows one problem and lets the student open its parts.
static void practiseProblem(int si, int pi) {
    FinalProblem& p = exam.sets[si].problems[pi];
    printLine();
    cout << exam.sets[si].title << "   " << p.id
         << (p.id[0] == 'T' ? "  (theory question)" : "") << "\n";
    printLine();
    cout << p.question << "\n";
    if (!p.image.empty()) {
        cout << "(This problem has a picture: see the window version.)\n";
    }
    cout << "\nSolve it on paper first.\n";

    while (true) {
        cout << "\n1. Hint   2. Solution   3. Answer   4. Got it   5. Not yet   0. Back\n";
        int c = readInt("Choose: ", 0, 5);
        if (c == 0) {
            return;
        }
        printLine();
        if (c == 1) {
            cout << "HINT\n" << p.hint << "\n";
        } else if (c == 2) {
            cout << "SOLUTION\n" << p.solution << "\n";
        } else if (c == 3) {
            cout << "ANSWER\n" << p.answer << "\n";
        } else {
            if (c == 4) {
                p.solved++;
                cout << "Marked as solved.\n";
            } else {
                p.notYet++;
                cout << "Marked as not yet. It will come up more often in random mode.\n";
            }
            saveFinalProgress(exam);
            return;
        }
    }
}

void runFinal(Module& m) {
    if (!loadFinalExam(m.folder, exam)) {
        cout << "There are no final exam problems for " << m.name << " yet.\n";
        return;
    }
    while (true) {
        printLine();
        cout << "FINAL EXAM PRACTICE\n";
        printLine();
        for (int i = 0; i < exam.setCount; i++) {
            cout << "  " << (i + 1) << ". " << exam.sets[i].title << "   ("
                 << countSolved(exam.sets[i]) << " of " << exam.sets[i].count
                 << " solved)\n";
        }
        cout << "  " << (exam.setCount + 1) << ". Random problem from all sets\n";
        cout << "  0. Back to the main menu\n";
        int c = readInt("Choose: ", 0, exam.setCount + 1);
        if (c == 0) {
            return;
        }
        int si = 0, pi = 0;
        if (c == exam.setCount + 1) {
            pickRandomProblem(exam, -1, si, pi);
            practiseProblem(si, pi);
            continue;
        }
        si = c - 1;
        FinalSet& s = exam.sets[si];
        cout << "Problems:";
        for (int j = 0; j < s.count; j++) {
            cout << (j % 10 == 0 ? "\n  " : "  ") << (j + 1) << "=" << s.problems[j].id;
        }
        cout << "\n  0 = random problem from this set\n";
        int k = readInt("Problem number: ", 0, s.count);
        if (k == 0) {
            pickRandomProblem(exam, si, si, pi);
        } else {
            pi = k - 1;
        }
        practiseProblem(si, pi);
    }
}
