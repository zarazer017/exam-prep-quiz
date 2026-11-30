// features.h
// The main features of the program. Each one is in its own .cpp file.

#ifndef FEATURES_H
#define FEATURES_H

#include "models.h"

// quiz.cpp: asks one question, returns true if the answer was right.
bool askQuestion(const Question& q, int number, int total);

// quiz.cpp: a quiz on all covered topics (topicIndex = -1) or on one topic.
void runQuiz(Module& m, int topicIndex);

// learn.cpp: shows the explanation of a topic, then offers a test on it.
void runLearn(Module& m);

// review.cpp: asks again the questions that were answered wrong.
void runReview(Module& m);

// stats.cpp: percentage of correct answers per topic and the weakest topic.
void showStats(const Module& m);

// admin.cpp: add/edit/delete questions, add topics, mark topics as covered.
void runAdmin(Module& m);

// final_menu.cpp: practice the problem sets of the final exam
// (hint, worked solution and answer for every problem).
void runFinal(Module& m);

#endif
