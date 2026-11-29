// admin.cpp
// Admin mode for an instructor or group leader:
// keep the subject up to date during the semester.

#include "features.h"
#include "input.h"
#include "module_utils.h"
#include "file_io.h"

#include <iostream>
#include <iomanip>
#include <string>

using namespace std;

// Simple password so students do not change questions by accident.
// (Not real security: it is visible in the source code.)
const string ADMIN_PASSWORD = "admin123";

static void listTopics(const Module& m) {
    cout << "\n" << left << setw(5) << "ID" << setw(11) << "Week" << setw(9) << "Covered"
         << setw(11) << "Questions" << "Title\n";
    for (int i = 0; i < m.topicCount; i++) {
        const Topic& t = m.topics[i];
        cout << left << setw(5) << t.id << setw(11) << t.week
             << setw(9) << (t.covered ? "yes" : "no")
             << setw(11) << countQuestions(m, t.id) << t.title << "\n";
    }
}

static void toggleCovered(Module& m) {
    cout << "Which topic do you want to change?\n";
    int t = chooseTopic(m, false);
    if (t == -1) {
        return;
    }
    m.topics[t].covered = !m.topics[t].covered;
    cout << "\"" << m.topics[t].title << "\" is now "
         << (m.topics[t].covered ? "COVERED (appears in quizzes)." : "NOT covered (hidden from quizzes).")
         << "\n";
    saveModule(m);
}

static void addTopic(Module& m) {
    if (m.topicCount >= MAX_TOPICS) {
        cout << "Cannot add more topics (limit " << MAX_TOPICS << ").\n";
        return;
    }
    int newId = 1;
    for (int i = 0; i < m.topicCount; i++) {
        if (m.topics[i].id >= newId) {
            newId = m.topics[i].id + 1;
        }
    }
    Topic& t = m.topics[m.topicCount];
    t.id = newId;
    t.week = readText("Week label (e.g. Week 12): ");
    t.title = readText("Topic title: ");
    t.covered = askYesNo("Is this topic already covered in class?");
    t.correct = 0;
    t.attempted = 0;
    m.topicCount++;
    saveModule(m);
    cout << "Topic added with ID " << newId << ".\n";
    cout << "To add an explanation, create the file explanations/topic_" << newId
         << ".txt in the subject folder.\n";
}

static void listQuestions(const Module& m, int topicId) {
    bool any = false;
    for (int i = 0; i < m.questionCount; i++) {
        if (m.questions[i].topicId == topicId) {
            cout << "  [ID " << m.questions[i].id << "] " << m.questions[i].text << "\n";
            any = true;
        }
    }
    if (!any) {
        cout << "  (no questions in this topic)\n";
    }
}

// Reads the question text, 4 options and the right option number into q.
static void enterQuestionData(Question& q) {
    q.text = readText("Question text: ");
    for (int i = 0; i < NUM_OPTIONS; i++) {
        q.options[i] = readText("Option " + to_string(i + 1) + ": ");
    }
    q.correct = readInt("Number of the correct option (1-4): ", 1, NUM_OPTIONS);
}

static void addQuestion(Module& m) {
    if (m.questionCount >= MAX_QUESTIONS) {
        cout << "Cannot add more questions (limit " << MAX_QUESTIONS << ").\n";
        return;
    }
    cout << "Add the question to which topic?\n";
    int t = chooseTopic(m, false);
    if (t == -1) {
        return;
    }
    int newId = 1;
    for (int i = 0; i < m.questionCount; i++) {
        if (m.questions[i].id >= newId) {
            newId = m.questions[i].id + 1;
        }
    }
    Question& q = m.questions[m.questionCount];
    q.id = newId;
    q.topicId = m.topics[t].id;
    q.inReview = false;
    q.streak = 0;
    enterQuestionData(q);
    m.questionCount++;
    saveModule(m);
    cout << "Question added with ID " << newId << ".\n";
}

// Asks for a question ID and returns its index, or -1.
static int pickQuestion(const Module& m) {
    cout << "Which topic is the question in?\n";
    int t = chooseTopic(m, false);
    if (t == -1) {
        return -1;
    }
    listQuestions(m, m.topics[t].id);
    int id = readInt("Question ID (0 = cancel): ", 0, 1000000);
    if (id == 0) {
        return -1;
    }
    int index = findQuestionIndex(m, id);
    if (index == -1) {
        cout << "No question with this ID.\n";
    }
    return index;
}

static void editQuestion(Module& m) {
    int index = pickQuestion(m);
    if (index == -1) {
        return;
    }
    Question& q = m.questions[index];
    cout << "Current question: " << q.text << "\n";
    for (int i = 0; i < NUM_OPTIONS; i++) {
        cout << "  " << (i + 1) << ") " << q.options[i] << (q.correct == i + 1 ? "   <- correct" : "") << "\n";
    }
    cout << "Enter the new version:\n";
    enterQuestionData(q);
    q.inReview = false;      // old mistakes no longer apply to the new text
    q.streak = 0;
    saveModule(m);
    cout << "Question updated.\n";
}

static void deleteQuestion(Module& m) {
    int index = pickQuestion(m);
    if (index == -1) {
        return;
    }
    cout << "Delete: " << m.questions[index].text << "\n";
    if (!askYesNo("Are you sure?")) {
        return;
    }
    // Shift the rest of the array one place to the left.
    for (int i = index; i < m.questionCount - 1; i++) {
        m.questions[i] = m.questions[i + 1];
    }
    m.questionCount--;
    saveModule(m);
    cout << "Question deleted.\n";
}

static void resetProgress(Module& m) {
    if (!askYesNo("Reset all statistics and Mistake Review for this subject?")) {
        return;
    }
    for (int i = 0; i < m.topicCount; i++) {
        m.topics[i].correct = 0;
        m.topics[i].attempted = 0;
    }
    for (int i = 0; i < m.questionCount; i++) {
        m.questions[i].inReview = false;
        m.questions[i].streak = 0;
    }
    saveModule(m);
    cout << "Progress reset.\n";
}

void runAdmin(Module& m) {
    cout << "Admin password: ";
    string password;
    getline(cin, password);
    if (password != ADMIN_PASSWORD) {
        cout << "Wrong password. Back to the main menu.\n";
        return;
    }

    while (true) {
        printLine();
        cout << "ADMIN MODE: " << m.name << "\n";
        printLine();
        cout << "1. List topics\n"
             << "2. Mark a topic as covered / not covered\n"
             << "3. Add a new topic\n"
             << "4. List questions of a topic\n"
             << "5. Add a question\n"
             << "6. Edit a question\n"
             << "7. Delete a question\n"
             << "8. Reset student progress\n"
             << "0. Back to main menu\n";
        int choice = readInt("Choose: ", 0, 8);
        switch (choice) {
            case 1: listTopics(m); break;
            case 2: toggleCovered(m); break;
            case 3: addTopic(m); break;
            case 4: {
                int t = chooseTopic(m, false);
                if (t != -1) {
                    listQuestions(m, m.topics[t].id);
                }
                break;
            }
            case 5: addQuestion(m); break;
            case 6: editQuestion(m); break;
            case 7: deleteQuestion(m); break;
            case 8: resetProgress(m); break;
            case 0: return;
        }
    }
}
