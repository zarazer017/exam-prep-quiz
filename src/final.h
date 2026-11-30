// final.h
// "Final Exam" practice: problem sets from the course with a hint, a worked
// solution and a short answer for every problem. Used by both versions.
//
// Files (in <subject folder>/final/):
//   sets.txt      file|title of each problem set
//   <set>.txt     problems: "### <id>", then parts "--- question", "--- hint",
//                 "--- solution", "--- answer". "@image <file>" in the question
//                 part adds a picture from final/images/.
//   progress.txt  file|id|solved|notYet  (created by the program)
//
// Written with help from an AI assistant (Claude, by Anthropic).

#ifndef FINAL_H
#define FINAL_H

#include <string>

const int MAX_FINAL_SETS = 10;
const int MAX_FINAL_PROBLEMS = 60;

struct FinalProblem {
    std::string id;          // "P17" or "T3" (T = theory question)
    std::string question;
    std::string hint;
    std::string solution;
    std::string answer;
    std::string image;       // picture file name, "" if none
    int solved;              // how many times the student marked "Got it"
    int notYet;              // how many times the student marked "Not yet"
};

struct FinalSet {
    std::string file;        // e.g. "forces.txt"
    std::string title;       // e.g. "Forces, Work, Energy and Power"
    FinalProblem problems[MAX_FINAL_PROBLEMS];
    int count;
};

struct FinalExam {
    std::string folder;      // <subject folder>/final
    FinalSet sets[MAX_FINAL_SETS];
    int setCount;
};

// Loads all problem sets and the saved progress. Returns false if there is
// no final/sets.txt for this subject.
bool loadFinalExam(const std::string& subjectFolder, FinalExam& fe);

// Saves the "Got it" / "Not yet" marks.
bool saveFinalProgress(const FinalExam& fe);

// Picks a random problem. setIndex = -1 means "from any set".
// Problems that were never solved, or marked "Not yet" more often than
// "Got it", are 3 times more likely. Returns false if there are no problems.
bool pickRandomProblem(const FinalExam& fe, int setIndex, int& outSet, int& outProblem);

// Number of problems in a set that are marked as solved more than "not yet".
int countSolved(const FinalSet& s);

#endif
