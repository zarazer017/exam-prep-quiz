// review.cpp
// Mistake Review: questions answered wrong come back until the student
// answers them right STREAK_TO_MASTER times in a row.

#include "features.h"
#include "input.h"
#include "module_utils.h"
#include "file_io.h"

#include <iostream>

using namespace std;

static int countInReview(const Module& m) {
    int count = 0;
    for (int i = 0; i < m.questionCount; i++) {
        if (m.questions[i].inReview) {
            count++;
        }
    }
    return count;
}

void runReview(Module& m) {
    printLine();
    cout << "MISTAKE REVIEW\n";
    printLine();

    // Remember which questions are in review when the session starts.
    int list[MAX_QUESTIONS];
    int total = 0;
    for (int i = 0; i < m.questionCount; i++) {
        if (m.questions[i].inReview) {
            list[total] = i;
            total++;
        }
    }
    if (total == 0) {
        cout << "No mistakes to review. Take a quiz first, or well done!\n";
        return;
    }
    cout << total << " question(s) to review. Answer each one correctly "
         << STREAK_TO_MASTER << " times in a row to master it.\n";

    int score = 0;
    for (int k = 0; k < total; k++) {
        Question& q = m.questions[list[k]];
        cout << "(correct in a row so far: " << q.streak << ")";
        bool ok = askQuestion(q, k + 1, total);
        if (ok) {
            score++;
        }
        recordAnswer(m, q, ok);
    }

    printLine();
    cout << "Review finished: " << score << " / " << total << " correct.\n";
    cout << "Questions still in review: " << countInReview(m) << "\n";
    printLine();
    saveModule(m);
}
