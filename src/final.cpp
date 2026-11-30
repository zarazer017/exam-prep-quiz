// final.cpp
// Loading and saving for the Final Exam practice (see final.h).
//
// Written with help from an AI assistant (Claude, by Anthropic).

#include "final.h"

#include <fstream>
#include <sstream>
#include <cstdlib>

using namespace std;

static void stripCR(string& line) {
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
}

// Removes empty lines at the end of a text part.
static string trimEnd(const string& s) {
    size_t end = s.find_last_not_of("\n ");
    return (end == string::npos) ? "" : s.substr(0, end + 1);
}

static bool isMastered(const FinalProblem& p) {
    return p.solved > 0 && p.solved > p.notYet;
}

// Reads one problem-set file into s.
static void loadSetFile(const string& path, FinalSet& s) {
    ifstream in(path.c_str());
    s.count = 0;
    if (!in) {
        return;
    }
    FinalProblem* p = NULL;   // problem being filled
    string* part = NULL;      // which text part the lines go to
    string line;
    while (getline(in, line)) {
        stripCR(line);
        if (line.compare(0, 4, "### ") == 0) {
            if (s.count >= MAX_FINAL_PROBLEMS) {
                break;
            }
            p = &s.problems[s.count++];
            p->id = line.substr(4);
            p->question = p->hint = p->solution = p->answer = p->image = "";
            p->solved = p->notYet = 0;
            part = NULL;
        } else if (p == NULL) {
            continue;                      // comments before the first problem
        } else if (line == "--- question") {
            part = &p->question;
        } else if (line == "--- hint") {
            part = &p->hint;
        } else if (line == "--- solution") {
            part = &p->solution;
        } else if (line == "--- answer") {
            part = &p->answer;
        } else if (line.compare(0, 7, "@image ") == 0) {
            p->image = line.substr(7);
        } else if (part != NULL) {
            *part += line + "\n";
        }
    }
    for (int i = 0; i < s.count; i++) {
        FinalProblem& q = s.problems[i];
        q.question = trimEnd(q.question);
        q.hint = trimEnd(q.hint);
        q.solution = trimEnd(q.solution);
        q.answer = trimEnd(q.answer);
    }
}

bool loadFinalExam(const string& subjectFolder, FinalExam& fe) {
    fe.folder = subjectFolder + "/final";
    fe.setCount = 0;
    ifstream in((fe.folder + "/sets.txt").c_str());
    if (!in) {
        return false;
    }
    string line;
    while (getline(in, line) && fe.setCount < MAX_FINAL_SETS) {
        stripCR(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        size_t bar = line.find('|');
        if (bar == string::npos) {
            continue;
        }
        FinalSet& s = fe.sets[fe.setCount];
        s.file = line.substr(0, bar);
        s.title = line.substr(bar + 1);
        loadSetFile(fe.folder + "/" + s.file, s);
        if (s.count > 0) {
            fe.setCount++;
        }
    }

    // Saved progress: file|id|solved|notYet
    ifstream prog((fe.folder + "/progress.txt").c_str());
    while (getline(prog, line)) {
        stripCR(line);
        stringstream ss(line);
        string file, id, a, b;
        if (!getline(ss, file, '|') || !getline(ss, id, '|') ||
            !getline(ss, a, '|') || !getline(ss, b)) {
            continue;
        }
        for (int i = 0; i < fe.setCount; i++) {
            if (fe.sets[i].file != file) continue;
            for (int j = 0; j < fe.sets[i].count; j++) {
                if (fe.sets[i].problems[j].id == id) {
                    fe.sets[i].problems[j].solved = atoi(a.c_str());
                    fe.sets[i].problems[j].notYet = atoi(b.c_str());
                }
            }
        }
    }
    return fe.setCount > 0;
}

bool saveFinalProgress(const FinalExam& fe) {
    ofstream out((fe.folder + "/progress.txt").c_str());
    if (!out) {
        return false;
    }
    for (int i = 0; i < fe.setCount; i++) {
        for (int j = 0; j < fe.sets[i].count; j++) {
            const FinalProblem& p = fe.sets[i].problems[j];
            if (p.solved > 0 || p.notYet > 0) {
                out << fe.sets[i].file << "|" << p.id << "|" << p.solved << "|"
                    << p.notYet << "\n";
            }
        }
    }
    return true;
}

bool pickRandomProblem(const FinalExam& fe, int setIndex, int& outSet, int& outProblem) {
    int total = 0;
    for (int i = 0; i < fe.setCount; i++) {
        if (setIndex != -1 && i != setIndex) continue;
        for (int j = 0; j < fe.sets[i].count; j++) {
            total += isMastered(fe.sets[i].problems[j]) ? 1 : 3;
        }
    }
    if (total == 0) {
        return false;
    }
    int r = rand() % total;
    for (int i = 0; i < fe.setCount; i++) {
        if (setIndex != -1 && i != setIndex) continue;
        for (int j = 0; j < fe.sets[i].count; j++) {
            r -= isMastered(fe.sets[i].problems[j]) ? 1 : 3;
            if (r < 0) {
                outSet = i;
                outProblem = j;
                return true;
            }
        }
    }
    return false;
}

int countSolved(const FinalSet& s) {
    int n = 0;
    for (int j = 0; j < s.count; j++) {
        if (isMastered(s.problems[j])) n++;
    }
    return n;
}
