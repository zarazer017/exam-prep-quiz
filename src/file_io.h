// file_io.h
// Loading and saving all data in plain .txt files.
//
// Files of one subject (for example data/physics/):
//   topics.txt     id|week|title|covered(1 or 0)
//   questions.txt  id|topicId|question|optionA|optionB|optionC|optionD|correct(1-4)
//   stats.txt      topicId|correct|attempted          (written by the program)
//   mistakes.txt   questionId|streak                  (written by the program)
//   explanations/topic_<id>.txt   text for Learn mode, pages separated by "---"
// Lines starting with '#' are comments and are skipped.

#ifndef FILE_IO_H
#define FILE_IO_H

#include <string>
#include "models.h"

// Finds the data folder ("data" or "../data"). Returns "" if not found.
std::string findDataDir();

// Splits "a|b|c" into parts[]. Returns how many parts were found.
int splitLine(const std::string& line, char sep, std::string parts[], int maxParts);

// Reads data/subjects.txt (name|folder). Returns false if the file is missing.
bool loadSubjects(const std::string& dataDir, Subject subjects[], int& count);

// Loads topics, questions, statistics and mistakes of one subject.
bool loadModule(Module& m);

// Saves everything that can change while the program runs.
bool saveModule(const Module& m);

// Reads the explanation of a topic. Pages are returned in pages[].
// Returns the number of pages (0 if there is no explanation file yet).
int loadExplanation(const Module& m, int topicId, std::string pages[], int maxPages);

// Same for the plain-language "simple notes" (notes/topic_<id>.txt).
int loadNotes(const Module& m, int topicId, std::string pages[], int maxPages);

// A page may start with a line "@image <file>.png" (picture for the window
// version). This removes that line from the page and returns the file name,
// or "" if the page has no picture.
std::string takeImageTag(std::string& page);

#endif
