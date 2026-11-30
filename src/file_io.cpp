// file_io.cpp
// Implementation of loading and saving (see file_io.h for the file formats).

#include "file_io.h"
#include "module_utils.h"

#include <fstream>
#include <iostream>
#include <cstdlib>

using namespace std;

// Converts text to int. Returns false if the text is not a number.
static bool toInt(const string& s, int& result) {
    if (s.empty()) {
        return false;
    }
    char* end = 0;
    long value = strtol(s.c_str(), &end, 10);
    if (*end != '\0') {
        return false;
    }
    result = (int)value;
    return true;
}

// Removes a Windows '\r' at the end of a line (files edited in Notepad).
static void stripCR(string& line) {
    if (!line.empty() && line[line.size() - 1] == '\r') {
        line.erase(line.size() - 1);
    }
}

// True if the line is empty or a comment.
static bool skipLine(const string& line) {
    return line.empty() || line[0] == '#';
}

static bool fileExists(const string& path) {
    ifstream f(path.c_str());
    return f.good();
}

string findDataDir() {
    if (fileExists("data/subjects.txt")) {
        return "data";
    }
    if (fileExists("../data/subjects.txt")) {
        return "../data";
    }
    return "";
}

int splitLine(const string& line, char sep, string parts[], int maxParts) {
    int count = 0;
    string current = "";
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == sep) {
            if (count < maxParts) {
                parts[count] = current;
            }
            count++;
            current = "";
        } else {
            current += line[i];
        }
    }
    if (count < maxParts) {
        parts[count] = current;
    }
    count++;
    return count;
}

bool loadSubjects(const string& dataDir, Subject subjects[], int& count) {
    count = 0;
    ifstream in((dataDir + "/subjects.txt").c_str());
    if (!in) {
        return false;
    }
    string line;
    string parts[2];
    while (getline(in, line) && count < MAX_SUBJECTS) {
        stripCR(line);
        if (skipLine(line)) {
            continue;
        }
        if (splitLine(line, '|', parts, 2) != 2) {
            cout << "Warning: bad line in subjects.txt skipped: " << line << "\n";
            continue;
        }
        subjects[count].name = parts[0];
        subjects[count].folder = dataDir + "/" + parts[1];
        count++;
    }
    return true;
}

// ---------- loading one subject ----------

static void loadTopics(Module& m) {
    m.topicCount = 0;
    ifstream in((m.folder + "/topics.txt").c_str());
    string line;
    string p[4];
    int lineNo = 0;
    while (getline(in, line)) {
        lineNo++;
        stripCR(line);
        if (skipLine(line)) {
            continue;
        }
        int id;
        int covered;
        if (splitLine(line, '|', p, 4) != 4 || !toInt(p[0], id) || !toInt(p[3], covered)) {
            cout << "Warning: topics.txt line " << lineNo << " is not valid, skipped.\n";
            continue;
        }
        if (m.topicCount >= MAX_TOPICS) {
            cout << "Warning: too many topics, the rest are ignored.\n";
            break;
        }
        Topic& t = m.topics[m.topicCount];
        t.id = id;
        t.week = p[1];
        t.title = p[2];
        t.covered = (covered == 1);
        t.correct = 0;
        t.attempted = 0;
        m.topicCount++;
    }
}

static void loadQuestions(Module& m) {
    m.questionCount = 0;
    ifstream in((m.folder + "/questions.txt").c_str());
    string line;
    string p[8];
    int lineNo = 0;
    while (getline(in, line)) {
        lineNo++;
        stripCR(line);
        if (skipLine(line)) {
            continue;
        }
        int id;
        int topicId;
        int correct;
        bool ok = splitLine(line, '|', p, 8) == 8 && toInt(p[0], id) &&
                  toInt(p[1], topicId) && toInt(p[7], correct) &&
                  correct >= 1 && correct <= NUM_OPTIONS;
        if (!ok) {
            cout << "Warning: questions.txt line " << lineNo << " is not valid, skipped.\n";
            continue;
        }
        if (m.questionCount >= MAX_QUESTIONS) {
            cout << "Warning: too many questions, the rest are ignored.\n";
            break;
        }
        Question& q = m.questions[m.questionCount];
        q.id = id;
        q.topicId = topicId;
        q.text = p[2];
        for (int i = 0; i < NUM_OPTIONS; i++) {
            q.options[i] = p[3 + i];
        }
        q.correct = correct;
        q.inReview = false;
        q.streak = 0;
        m.questionCount++;
    }
}

// stats.txt and mistakes.txt may not exist on the first run. That is fine.
static void loadStats(Module& m) {
    ifstream in((m.folder + "/stats.txt").c_str());
    string line;
    string p[3];
    while (getline(in, line)) {
        stripCR(line);
        if (skipLine(line)) {
            continue;
        }
        int topicId, correct, attempted;
        if (splitLine(line, '|', p, 3) == 3 && toInt(p[0], topicId) &&
            toInt(p[1], correct) && toInt(p[2], attempted)) {
            int index = findTopicIndex(m, topicId);
            if (index != -1) {
                m.topics[index].correct = correct;
                m.topics[index].attempted = attempted;
            }
        }
    }
}

static void loadMistakes(Module& m) {
    ifstream in((m.folder + "/mistakes.txt").c_str());
    string line;
    string p[2];
    while (getline(in, line)) {
        stripCR(line);
        if (skipLine(line)) {
            continue;
        }
        int questionId, streak;
        if (splitLine(line, '|', p, 2) == 2 && toInt(p[0], questionId) && toInt(p[1], streak)) {
            int index = findQuestionIndex(m, questionId);
            if (index != -1) {
                m.questions[index].inReview = true;
                m.questions[index].streak = streak;
            }
        }
    }
}

bool loadModule(Module& m) {
    if (!fileExists(m.folder + "/topics.txt") || !fileExists(m.folder + "/questions.txt")) {
        return false;
    }
    loadTopics(m);
    loadQuestions(m);
    loadStats(m);
    loadMistakes(m);
    return true;
}

// ---------- saving ----------

bool saveModule(const Module& m) {
    ofstream topics((m.folder + "/topics.txt").c_str());
    ofstream questions((m.folder + "/questions.txt").c_str());
    ofstream stats((m.folder + "/stats.txt").c_str());
    ofstream mistakes((m.folder + "/mistakes.txt").c_str());
    if (!topics || !questions || !stats || !mistakes) {
        cout << "Error: could not write the data files in " << m.folder << "\n";
        return false;
    }

    topics << "# id|week|title|covered (1 = already taught, 0 = not yet)\n";
    for (int i = 0; i < m.topicCount; i++) {
        const Topic& t = m.topics[i];
        topics << t.id << "|" << t.week << "|" << t.title << "|" << (t.covered ? 1 : 0) << "\n";
    }

    questions << "# id|topicId|question|A|B|C|D|correct option (1-4)\n";
    for (int i = 0; i < m.questionCount; i++) {
        const Question& q = m.questions[i];
        questions << q.id << "|" << q.topicId << "|" << q.text;
        for (int k = 0; k < NUM_OPTIONS; k++) {
            questions << "|" << q.options[k];
        }
        questions << "|" << q.correct << "\n";
    }

    stats << "# topicId|correct|attempted\n";
    for (int i = 0; i < m.topicCount; i++) {
        stats << m.topics[i].id << "|" << m.topics[i].correct << "|" << m.topics[i].attempted << "\n";
    }

    mistakes << "# questionId|correct answers in a row\n";
    for (int i = 0; i < m.questionCount; i++) {
        if (m.questions[i].inReview) {
            mistakes << m.questions[i].id << "|" << m.questions[i].streak << "\n";
        }
    }
    return true;
}

// ---------- explanations for Learn mode ----------

// Reads <module folder>/<subFolder>/topic_<id>.txt, split into pages by "---".
static int loadPages(const Module& m, const string& subFolder, int topicId,
                     string pages[], int maxPages) {
    string path = m.folder + "/" + subFolder + "/topic_" + to_string(topicId) + ".txt";
    ifstream in(path.c_str());
    if (!in) {
        return 0;
    }
    int count = 0;
    string current = "";
    string line;
    while (getline(in, line)) {
        stripCR(line);
        if (line == "---") {           // a line with --- starts a new page
            if (!current.empty() && count < maxPages) {
                pages[count++] = current;
            }
            current = "";
        } else {
            current += line + "\n";
        }
    }
    if (!current.empty() && count < maxPages) {
        pages[count++] = current;
    }
    return count;
}

int loadExplanation(const Module& m, int topicId, string pages[], int maxPages) {
    return loadPages(m, "explanations", topicId, pages, maxPages);
}

int loadNotes(const Module& m, int topicId, string pages[], int maxPages) {
    return loadPages(m, "notes", topicId, pages, maxPages);
}

std::string takeImageTag(string& page) {
    const string tag = "@image ";
    if (page.compare(0, tag.size(), tag) != 0) {
        return "";
    }
    size_t end = page.find('\n');
    string name = page.substr(tag.size(), end - tag.size());
    page = (end == string::npos) ? "" : page.substr(end + 1);
    return name;
}
