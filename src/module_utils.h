// module_utils.h
// Small helper functions used by several menus.

#ifndef MODULE_UTILS_H
#define MODULE_UTILS_H

#include "models.h"

// Position of a topic / question in its array, or -1 if not found.
int findTopicIndex(const Module& m, int topicId);
int findQuestionIndex(const Module& m, int questionId);

// How many questions belong to a topic.
int countQuestions(const Module& m, int topicId);

// Shows a numbered list of topics and lets the user pick one.
// onlyCovered = true shows only topics that are already taught.
// Returns the index in m.topics, or -1 if the list is empty or the user picks 0 (back).
int chooseTopic(const Module& m, bool onlyCovered);

// Updates statistics and Mistake Review after one answer.
void recordAnswer(Module& m, Question& q, bool wasCorrect);

#endif
