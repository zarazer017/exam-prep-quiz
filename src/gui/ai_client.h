// ai_client.h
// "Ask AI" feature of the window version: sends a question about a topic
// to the Claude API (Anthropic) and returns the answer as plain text.
//
// The API key is NEVER stored in the project. It is read from:
//   1) the environment variable ANTHROPIC_API_KEY, or
//   2) the file ~/.config/discipline/api_key
// Without a key the rest of the program works normally.
//
// Written with help from an AI assistant (Claude, by Anthropic).

#ifndef AI_CLIENT_H
#define AI_CLIENT_H

#include <string>

// Returns the API key, or an empty string if there is none.
std::string findApiKey();

// Asks Claude about a topic.
//   topicTitle - name of the topic
//   lectureText - the lecture explanation, sent as the source material
//   question   - the student's question (empty = "make a simple summary")
// On success returns true and puts the answer in "answer".
// On failure returns false and puts a readable error message in "answer".
bool askClaude(const std::string& apiKey, const std::string& topicTitle,
               const std::string& lectureText, const std::string& question,
               std::string& answer);

#endif
