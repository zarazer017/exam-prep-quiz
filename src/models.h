// models.h
// Data structures shared by every part of the program.
//
// Note on sources: this code was written with help from an AI assistant
// (Claude, by Anthropic). It is acknowledged here and in the report,
// as the course rules require.

#ifndef MODELS_H
#define MODELS_H

#include <string>

// Fixed sizes for our arrays. Big enough for one subject for a whole semester.
const int MAX_SUBJECTS  = 10;
const int MAX_TOPICS    = 50;
const int MAX_QUESTIONS = 500;
const int NUM_OPTIONS   = 4;

// How many correct answers in a row remove a question from Mistake Review.
const int STREAK_TO_MASTER = 2;

// One subject (module) listed in data/subjects.txt, e.g. Physics.
struct Subject {
    std::string name;    // shown in the menu
    std::string folder;  // folder inside data/, e.g. "physics"
};

// One topic of a subject, usually one lecture week.
struct Topic {
    int id;
    std::string week;    // label such as "Week 7"
    std::string title;
    bool covered;        // true = already taught, so it appears in quizzes
    int correct;         // statistics: correct answers on this topic
    int attempted;       // statistics: answered questions on this topic
};

// One multiple-choice question.
struct Question {
    int id;
    int topicId;
    std::string text;
    std::string options[NUM_OPTIONS];
    int correct;         // number of the right option, 1..4
    bool inReview;       // true = answered wrong, waiting in Mistake Review
    int streak;          // correct answers in a row while in review
};

// Everything the program knows about the subject that is open now.
struct Module {
    std::string name;
    std::string folder;  // full path to the subject folder
    Topic topics[MAX_TOPICS];
    int topicCount;
    Question questions[MAX_QUESTIONS];
    int questionCount;
};

#endif
