// quiz.cpp
// Take a Quiz: questions in random order, 4 options, score at the end.

#include "features.h"
#include "input.h"
#include "module_utils.h"
#include "file_io.h"

#include <iostream>
#include <cstdlib>

using namespace std;

bool askQuestion(const Question& q, int number, int total) {
    cout << "\nQuestion " << number << " of " << total << "\n";
    cout << q.text << "\n";
    for (int i = 0; i < NUM_OPTIONS; i++) {
        cout << "  " << (i + 1) << ") " << q.options[i] << "\n";
    }
    int answer = readInt("Your answer (1-4): ", 1, NUM_OPTIONS);
    if (answer == q.correct) {
        cout << "  Correct!\n";
        return true;
    }
    cout << "  Wrong. The right answer is " << q.correct << ") "
         << q.options[q.correct - 1] << "\n";
    return false;
}

// Fisher-Yates shuffle: mixes the array into a random order.
static void shuffle(int arr[], int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}

void runQuiz(Module& m, int topicIndex) {
    // 1) Collect the questions that may appear in this quiz.
    int pool[MAX_QUESTIONS];
    int poolSize = 0;
    for (int i = 0; i < m.questionCount; i++) {
        int t = findTopicIndex(m, m.questions[i].topicId);
        if (t == -1) {
            continue;
        }
        bool fits;
        if (topicIndex == -1) {
            fits = m.topics[t].covered;           // whole quiz: only taught topics
        } else {
            fits = (t == topicIndex);             // one chosen topic
        }
        if (fits) {
            pool[poolSize] = i;
            poolSize++;
        }
    }

    if (poolSize == 0) {
        cout << "There are no questions for this choice yet.\n";
        cout << "(An admin can add them in Admin mode.)\n";
        return;
    }

    // 2) How many questions?
    cout << poolSize << " questions available.\n";
    int count = readInt("How many questions do you want? ", 1, poolSize);

    // 3) Random order, then ask.
    shuffle(pool, poolSize);
    int score = 0;
    for (int k = 0; k < count; k++) {
        Question& q = m.questions[pool[k]];
        bool ok = askQuestion(q, k + 1, count);
        if (ok) {
            score++;
        }
        recordAnswer(m, q, ok);
    }

    // 4) Result.
    printLine();
    int percent = score * 100 / count;
    cout << "Your score: " << score << " / " << count << " (" << percent << "%)\n";
    if (percent >= 80) {
        cout << "Great job!\n";
    } else if (percent >= 50) {
        cout << "Not bad. Try Mistake Review to fix the wrong answers.\n";
    } else {
        cout << "Keep practising. Read the topic in Learn mode and try again.\n";
    }
    printLine();
    saveModule(m);
}
