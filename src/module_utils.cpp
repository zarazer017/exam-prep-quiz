// module_utils.cpp
// Helper functions shared by the menus.

#include "module_utils.h"
#include "input.h"

#include <iostream>

using namespace std;

int findTopicIndex(const Module& m, int topicId) {
    for (int i = 0; i < m.topicCount; i++) {
        if (m.topics[i].id == topicId) {
            return i;
        }
    }
    return -1;
}

int findQuestionIndex(const Module& m, int questionId) {
    for (int i = 0; i < m.questionCount; i++) {
        if (m.questions[i].id == questionId) {
            return i;
        }
    }
    return -1;
}

int countQuestions(const Module& m, int topicId) {
    int count = 0;
    for (int i = 0; i < m.questionCount; i++) {
        if (m.questions[i].topicId == topicId) {
            count++;
        }
    }
    return count;
}

int chooseTopic(const Module& m, bool onlyCovered) {
    // listIndex[k] remembers which topic is shown as number k+1.
    int listIndex[MAX_TOPICS];
    int shown = 0;
    for (int i = 0; i < m.topicCount; i++) {
        if (onlyCovered && !m.topics[i].covered) {
            continue;
        }
        listIndex[shown] = i;
        shown++;
        cout << "  " << shown << ". [" << m.topics[i].week << "] " << m.topics[i].title;
        if (!m.topics[i].covered) {
            cout << "  (not covered yet)";
        }
        cout << "\n";
    }
    if (shown == 0) {
        cout << "  No topics available.\n";
        return -1;
    }
    cout << "  0. Back\n";
    int choice = readInt("Choose a topic: ", 0, shown);
    if (choice == 0) {
        return -1;
    }
    return listIndex[choice - 1];
}

void recordAnswer(Module& m, Question& q, bool wasCorrect) {
    // 1) Topic statistics
    int t = findTopicIndex(m, q.topicId);
    if (t != -1) {
        m.topics[t].attempted++;
        if (wasCorrect) {
            m.topics[t].correct++;
        }
    }

    // 2) Mistake Review: a wrong answer puts the question into review.
    //    It leaves review after STREAK_TO_MASTER correct answers in a row.
    if (!wasCorrect) {
        q.inReview = true;
        q.streak = 0;
    } else if (q.inReview) {
        q.streak++;
        if (q.streak >= STREAK_TO_MASTER) {
            q.inReview = false;
            q.streak = 0;
            cout << "  This question is now mastered and leaves Mistake Review!\n";
        }
    }
}
