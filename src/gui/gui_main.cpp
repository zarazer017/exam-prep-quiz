// gui_main.cpp
// Window version of Exam Prep Quiz, built with the FLTK library (www.fltk.org).
//
// It uses the SAME data structures and the SAME file loading/saving code as the
// console version (models.h, file_io.cpp, module_utils.cpp). Only the user
// interface is different: buttons and screens instead of typed numbers.
//
// Screens (each one is an Fl_Group; we show one group and hide the others):
//   Home       - choose a topic, start Learn / Quiz / Review / Statistics / Admin
//   Learn      - explanation pages with Back / Next, then "Take a test"
//   Quiz       - one question, 4 answer buttons, green/red feedback, score
//   Statistics - percentage per topic and the weakest topic
//   Admin      - mark topics as covered, add or delete questions, reset progress
//
// Written with help from an AI assistant (Claude, by Anthropic);
// this is acknowledged in the report as the course rules require.

#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Group.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Spinner.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Input.H>
#include <FL/fl_ask.H>

#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <string>

#include "../models.h"
#include "../file_io.h"
#include "../module_utils.h"

using namespace std;

// ---------- sizes and colours ----------
const int WIN_W = 860;
const int WIN_H = 600;
const int MAX_PAGES = 30;

const Fl_Color COLOR_BG      = fl_rgb_color(245, 247, 250);
const Fl_Color COLOR_PRIMARY = fl_rgb_color(37, 99, 235);   // blue buttons
const Fl_Color COLOR_GOOD    = fl_rgb_color(22, 163, 74);   // green = correct
const Fl_Color COLOR_BAD     = fl_rgb_color(220, 38, 38);   // red = wrong
const Fl_Color COLOR_ANSWER  = fl_rgb_color(255, 255, 255);

// The whole subject is kept here (static = not on the small stack).
static Module module;

// ======================================================================
// QuizApp: one object that owns all screens and the current state.
// ======================================================================
class QuizApp {
public:
    QuizApp();
    void show(int argc, char** argv) { window->show(argc, argv); }

private:
    // --- window and screens ---
    Fl_Double_Window* window;
    Fl_Group* homeScreen;
    Fl_Group* learnScreen;
    Fl_Group* quizScreen;
    Fl_Group* statsScreen;
    Fl_Group* adminScreen;

    // --- home screen widgets ---
    Fl_Choice* topicChoice;        // list of covered topics
    Fl_Spinner* countSpinner;      // how many questions in a quiz
    Fl_Box* homeInfo;
    int choiceToTopic[MAX_TOPICS]; // item number in topicChoice -> index in module.topics

    // --- learn screen widgets and state ---
    Fl_Box* learnTitle;
    Fl_Box* learnPageLabel;
    Fl_Text_Display* learnText;
    Fl_Text_Buffer* learnBuffer;
    Fl_Button* learnPrev;
    Fl_Button* learnNext;
    string pages[MAX_PAGES];
    int pageCount;
    int currentPage;
    int learnTopic;                // index in module.topics

    // --- quiz screen widgets and state ---
    Fl_Box* quizTitle;
    Fl_Box* quizProgress;
    Fl_Box* questionBox;
    Fl_Button* answerButtons[NUM_OPTIONS];
    Fl_Box* feedbackBox;
    Fl_Button* nextButton;
    int pool[MAX_QUESTIONS];       // indexes of questions in this quiz
    int poolSize;
    int position;                  // which question we are on
    int score;
    bool answered;                 // true after the user clicked an answer
    bool reviewMode;               // true = Mistake Review, false = normal quiz
    string questionText;           // FLTK labels keep a pointer, so we store text here
    string answerText[NUM_OPTIONS];
    string progressText;
    string feedbackText;

    // --- statistics screen ---
    Fl_Text_Display* statsText;
    Fl_Text_Buffer* statsBuffer;

    // --- admin screen ---
    Fl_Hold_Browser* topicBrowser;
    Fl_Hold_Browser* questionBrowser;
    Fl_Input* inQuestion;
    Fl_Input* inOption[NUM_OPTIONS];
    Fl_Choice* inCorrect;

    // --- building the screens ---
    Fl_Button* makeButton(int x, int y, int w, int h, const char* label, Fl_Callback* cb);
    void buildHome();
    void buildLearn();
    void buildQuiz();
    void buildStats();
    void buildAdmin();
    void showScreen(Fl_Group* screen);

    // --- actions ---
    void refreshHome();
    void startLearn();
    void showPage();
    void startQuiz(int topicIndex, bool review);
    void showQuestion();
    void answer(int option);
    void nextQuestion();
    void showStats();
    void openAdmin();
    void refreshAdminTopics();
    void refreshAdminQuestions();
    int selectedAdminTopic();

    // --- FLTK callbacks (static functions, "data" points to the QuizApp) ---
    static void cbLearn(Fl_Widget*, void* d)       { ((QuizApp*)d)->startLearn(); }
    static void cbQuizAll(Fl_Widget*, void* d)     { ((QuizApp*)d)->startQuiz(-1, false); }
    static void cbQuizTopic(Fl_Widget*, void* d);
    static void cbReview(Fl_Widget*, void* d)      { ((QuizApp*)d)->startQuiz(-1, true); }
    static void cbStats(Fl_Widget*, void* d)       { ((QuizApp*)d)->showStats(); }
    static void cbAdmin(Fl_Widget*, void* d)       { ((QuizApp*)d)->openAdmin(); }
    static void cbHome(Fl_Widget*, void* d);
    static void cbExit(Fl_Widget*, void* d);
    static void cbPrev(Fl_Widget*, void* d);
    static void cbNext(Fl_Widget*, void* d);
    static void cbLearnTest(Fl_Widget*, void* d);
    static void cbAnswer(Fl_Widget* w, void* d);
    static void cbNextQuestion(Fl_Widget*, void* d) { ((QuizApp*)d)->nextQuestion(); }
    static void cbAdminTopicSelected(Fl_Widget*, void* d) { ((QuizApp*)d)->refreshAdminQuestions(); }
    static void cbToggleCovered(Fl_Widget*, void* d);
    static void cbAddQuestion(Fl_Widget*, void* d);
    static void cbDeleteQuestion(Fl_Widget*, void* d);
    static void cbResetProgress(Fl_Widget*, void* d);
};

// ----------------------------------------------------------------------
// Building the window
// ----------------------------------------------------------------------

QuizApp::QuizApp() {
    pageCount = 0;
    currentPage = 0;
    learnTopic = -1;
    poolSize = 0;
    position = 0;
    score = 0;
    answered = false;
    reviewMode = false;

    window = new Fl_Double_Window(WIN_W, WIN_H, "Exam Prep Quiz");
    window->color(COLOR_BG);
    window->callback(cbExit, this);    // closing the window saves and exits

    buildHome();
    buildLearn();
    buildQuiz();
    buildStats();
    buildAdmin();

    window->end();
    showScreen(homeScreen);
}

Fl_Button* QuizApp::makeButton(int x, int y, int w, int h, const char* label, Fl_Callback* cb) {
    Fl_Button* b = new Fl_Button(x, y, w, h, label);
    b->color(COLOR_PRIMARY);
    b->labelcolor(FL_WHITE);
    b->labelsize(15);
    b->box(FL_FLAT_BOX);
    b->callback(cb, this);
    return b;
}

// A title bar at the top of every screen.
static Fl_Box* makeTitle(const char* text) {
    Fl_Box* t = new Fl_Box(0, 0, WIN_W, 60, text);
    t->box(FL_FLAT_BOX);
    t->color(fl_rgb_color(30, 41, 59));
    t->labelcolor(FL_WHITE);
    t->labelsize(22);
    t->labelfont(FL_HELVETICA_BOLD);
    return t;
}

void QuizApp::buildHome() {
    homeScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    makeTitle("Exam Prep Quiz");

    Fl_Box* subtitle = new Fl_Box(0, 70, WIN_W, 30, "Learn a topic, test yourself, fix your weak spots");
    subtitle->labelsize(16);

    topicChoice = new Fl_Choice(250, 120, 480, 32, "Topic:");
    topicChoice->labelsize(15);
    topicChoice->textsize(14);

    makeButton(250, 170, 230, 50, "Learn this topic", cbLearn);
    makeButton(500, 170, 230, 50, "Test on this topic", cbQuizTopic);

    countSpinner = new Fl_Spinner(400, 250, 80, 32, "Questions in a quiz:");
    countSpinner->minimum(1);
    countSpinner->maximum(50);
    countSpinner->value(10);
    countSpinner->labelsize(15);
    countSpinner->textsize(15);

    makeButton(250, 300, 480, 50, "Quiz on all covered topics", cbQuizAll);
    makeButton(250, 360, 230, 50, "Mistake review", cbReview);
    makeButton(500, 360, 230, 50, "Statistics", cbStats);
    makeButton(250, 420, 230, 50, "Admin mode", cbAdmin);
    Fl_Button* exitB = makeButton(500, 420, 230, 50, "Save and exit", cbExit);
    exitB->color(fl_rgb_color(100, 116, 139));

    homeInfo = new Fl_Box(0, 500, WIN_W, 60, "");
    homeInfo->labelsize(14);
    homeInfo->labelcolor(fl_rgb_color(71, 85, 105));

    homeScreen->end();
}

void QuizApp::buildLearn() {
    learnScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    learnTitle = makeTitle("");

    learnBuffer = new Fl_Text_Buffer();
    learnText = new Fl_Text_Display(30, 80, WIN_W - 60, 420);
    learnText->buffer(learnBuffer);
    learnText->textfont(FL_COURIER);   // fixed-width font keeps formulas aligned
    learnText->textsize(15);
    learnText->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);  // long lines wrap

    learnPrev = makeButton(30, 520, 140, 50, "< Back", cbPrev);
    learnPageLabel = new Fl_Box(180, 520, 200, 50, "");
    learnPageLabel->labelsize(15);
    learnNext = makeButton(390, 520, 140, 50, "Next >", cbNext);
    makeButton(550, 520, 150, 50, "Take a test", cbLearnTest);
    Fl_Button* home = makeButton(710, 520, 120, 50, "Menu", cbHome);
    home->color(fl_rgb_color(100, 116, 139));

    learnScreen->end();
}

void QuizApp::buildQuiz() {
    quizScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    quizTitle = makeTitle("Quiz");

    quizProgress = new Fl_Box(30, 70, WIN_W - 60, 30, "");
    quizProgress->labelsize(15);
    quizProgress->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    questionBox = new Fl_Box(30, 105, WIN_W - 60, 90, "");
    questionBox->labelsize(18);
    questionBox->labelfont(FL_HELVETICA_BOLD);
    questionBox->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    for (int i = 0; i < NUM_OPTIONS; i++) {
        Fl_Button* b = new Fl_Button(30, 205 + i * 62, WIN_W - 60, 52, "");
        b->box(FL_BORDER_BOX);
        b->color(COLOR_ANSWER);
        b->labelsize(16);
        b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
        b->callback(cbAnswer, this);
        answerButtons[i] = b;
    }

    feedbackBox = new Fl_Box(30, 455, WIN_W - 60, 50, "");
    feedbackBox->labelsize(16);
    feedbackBox->labelfont(FL_HELVETICA_BOLD);
    feedbackBox->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    nextButton = makeButton(560, 520, 140, 50, "Next >", cbNextQuestion);
    Fl_Button* home = makeButton(710, 520, 120, 50, "Menu", cbHome);
    home->color(fl_rgb_color(100, 116, 139));

    quizScreen->end();
}

void QuizApp::buildStats() {
    statsScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    makeTitle("Topic statistics");
    statsBuffer = new Fl_Text_Buffer();
    statsText = new Fl_Text_Display(30, 80, WIN_W - 60, 420);
    statsText->buffer(statsBuffer);
    statsText->textfont(FL_COURIER);
    statsText->textsize(15);
    Fl_Button* home = makeButton(710, 520, 120, 50, "Menu", cbHome);
    home->color(fl_rgb_color(100, 116, 139));
    statsScreen->end();
}

void QuizApp::buildAdmin() {
    adminScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    makeTitle("Admin mode");

    topicBrowser = new Fl_Hold_Browser(20, 90, 400, 220, "Topics ([x] = covered)");
    topicBrowser->align(FL_ALIGN_TOP_LEFT);
    topicBrowser->textsize(13);
    topicBrowser->callback(cbAdminTopicSelected, this);

    questionBrowser = new Fl_Hold_Browser(440, 90, 400, 220, "Questions of the selected topic");
    questionBrowser->align(FL_ALIGN_TOP_LEFT);
    questionBrowser->textsize(13);

    makeButton(20, 318, 200, 36, "Covered on / off", cbToggleCovered);
    Fl_Button* reset = makeButton(230, 318, 190, 36, "Reset progress", cbResetProgress);
    reset->color(fl_rgb_color(100, 116, 139));
    Fl_Button* del = makeButton(440, 318, 200, 36, "Delete question", cbDeleteQuestion);
    del->color(COLOR_BAD);

    inQuestion = new Fl_Input(130, 370, 710, 30, "New question:");
    for (int i = 0; i < NUM_OPTIONS; i++) {
        static const char* names[NUM_OPTIONS] = {"Option 1:", "Option 2:", "Option 3:", "Option 4:"};
        int col = i % 2;
        int row = i / 2;
        inOption[i] = new Fl_Input(130 + col * 390, 408 + row * 38, 320, 30, names[i]);
    }
    inCorrect = new Fl_Choice(130, 488, 80, 30, "Correct:");
    inCorrect->add("1|2|3|4");
    inCorrect->value(0);
    makeButton(230, 488, 230, 30, "Add question to topic", cbAddQuestion);

    Fl_Button* home = makeButton(710, 530, 120, 46, "Menu", cbHome);
    home->color(fl_rgb_color(100, 116, 139));
    adminScreen->end();
}

void QuizApp::showScreen(Fl_Group* screen) {
    homeScreen->hide();
    learnScreen->hide();
    quizScreen->hide();
    statsScreen->hide();
    adminScreen->hide();
    if (screen == homeScreen) {
        refreshHome();
    }
    screen->show();
    window->redraw();
}

// ----------------------------------------------------------------------
// Home
// ----------------------------------------------------------------------

void QuizApp::refreshHome() {
    topicChoice->clear();
    int items = 0;
    for (int i = 0; i < module.topicCount; i++) {
        if (!module.topics[i].covered) {
            continue;
        }
        // "/" and "|" have a special meaning in Fl_Choice labels, so we escape them.
        string label = "[" + module.topics[i].week + "] " + module.topics[i].title;
        string safe = "";
        for (size_t k = 0; k < label.size(); k++) {
            if (label[k] == '/' || label[k] == '|' || label[k] == '&' || label[k] == '_') {
                safe += '\\';
            }
            safe += label[k];
        }
        topicChoice->add(safe.c_str());
        choiceToTopic[items] = i;
        items++;
    }
    if (items > 0) {
        topicChoice->value(0);
    }

    int inReview = 0;
    for (int i = 0; i < module.questionCount; i++) {
        if (module.questions[i].inReview) {
            inReview++;
        }
    }
    static char info[200];
    snprintf(info, sizeof(info), "%s: %d topics, %d questions.   Questions in Mistake review: %d",
             module.name.c_str(), module.topicCount, module.questionCount, inReview);
    homeInfo->label(info);
}

// ----------------------------------------------------------------------
// Learn
// ----------------------------------------------------------------------

void QuizApp::startLearn() {
    if (topicChoice->value() < 0) {
        fl_message("There are no covered topics yet.");
        return;
    }
    learnTopic = choiceToTopic[topicChoice->value()];
    pageCount = loadExplanation(module, module.topics[learnTopic].id, pages, MAX_PAGES);
    if (pageCount == 0) {
        pages[0] = "There is no explanation for this topic yet.\n";
        pageCount = 1;
    }
    learnTitle->copy_label(module.topics[learnTopic].title.c_str());
    currentPage = 0;
    showPage();
    showScreen(learnScreen);
}

void QuizApp::showPage() {
    learnBuffer->text(pages[currentPage].c_str());
    static char label[50];
    snprintf(label, sizeof(label), "Page %d of %d", currentPage + 1, pageCount);
    learnPageLabel->label(label);
    if (currentPage == 0) learnPrev->deactivate(); else learnPrev->activate();
    if (currentPage == pageCount - 1) learnNext->deactivate(); else learnNext->activate();
    learnScreen->redraw();
}

void QuizApp::cbPrev(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    if (app->currentPage > 0) {
        app->currentPage--;
        app->showPage();
    }
}

void QuizApp::cbNext(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    if (app->currentPage < app->pageCount - 1) {
        app->currentPage++;
        app->showPage();
    }
}

void QuizApp::cbLearnTest(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    app->startQuiz(app->learnTopic, false);
}

void QuizApp::cbQuizTopic(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    if (app->topicChoice->value() < 0) {
        fl_message("There are no covered topics yet.");
        return;
    }
    app->startQuiz(app->choiceToTopic[app->topicChoice->value()], false);
}

// ----------------------------------------------------------------------
// Quiz and Mistake review
// ----------------------------------------------------------------------

// Fisher-Yates shuffle: mixes the array into a random order.
static void shuffle(int arr[], int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}

// topicIndex = -1 means all covered topics. review = true asks only mistakes.
void QuizApp::startQuiz(int topicIndex, bool review) {
    reviewMode = review;
    poolSize = 0;
    for (int i = 0; i < module.questionCount; i++) {
        int t = findTopicIndex(module, module.questions[i].topicId);
        if (t == -1) {
            continue;
        }
        bool fits;
        if (review) {
            fits = module.questions[i].inReview;
        } else if (topicIndex == -1) {
            fits = module.topics[t].covered;
        } else {
            fits = (t == topicIndex);
        }
        if (fits) {
            pool[poolSize++] = i;
        }
    }
    if (poolSize == 0) {
        fl_message(review ? "No mistakes to review. Take a quiz first, or well done!"
                          : "There are no questions for this choice yet.");
        return;
    }
    shuffle(pool, poolSize);
    if (!review && poolSize > (int)countSpinner->value()) {
        poolSize = (int)countSpinner->value();     // keep only the first N after shuffling
    }

    if (review) {
        quizTitle->label("Mistake review");
    } else if (topicIndex == -1) {
        quizTitle->label("Quiz: all covered topics");
    } else {
        quizTitle->copy_label(("Test: " + module.topics[topicIndex].title).c_str());
    }
    position = 0;
    score = 0;
    showQuestion();
    showScreen(quizScreen);
}

void QuizApp::showQuestion() {
    const Question& q = module.questions[pool[position]];
    answered = false;

    char buf[120];
    if (reviewMode) {
        snprintf(buf, sizeof(buf), "Question %d of %d   |   Score: %d   |   Correct in a row: %d of %d",
                 position + 1, poolSize, score, q.streak, STREAK_TO_MASTER);
    } else {
        snprintf(buf, sizeof(buf), "Question %d of %d   |   Score: %d", position + 1, poolSize, score);
    }
    progressText = buf;
    quizProgress->label(progressText.c_str());

    questionText = q.text;
    questionBox->label(questionText.c_str());

    for (int i = 0; i < NUM_OPTIONS; i++) {
        answerText[i] = "  " + to_string(i + 1) + ")  " + q.options[i];
        answerButtons[i]->label(answerText[i].c_str());
        answerButtons[i]->color(COLOR_ANSWER);
        answerButtons[i]->labelcolor(FL_BLACK);
        answerButtons[i]->activate();
    }
    feedbackText = "";
    feedbackBox->label("");
    nextButton->deactivate();
    quizScreen->redraw();
}

void QuizApp::cbAnswer(Fl_Widget* w, void* d) {
    QuizApp* app = (QuizApp*)d;
    for (int i = 0; i < NUM_OPTIONS; i++) {
        if (app->answerButtons[i] == w) {
            app->answer(i + 1);
        }
    }
}

void QuizApp::answer(int option) {
    if (answered) {
        return;                       // only the first click counts
    }
    answered = true;
    Question& q = module.questions[pool[position]];
    bool ok = (option == q.correct);
    if (ok) {
        score++;
    }

    // Colour the buttons: the right answer green, a wrong choice red.
    for (int i = 0; i < NUM_OPTIONS; i++) {
        if (i + 1 == q.correct) {
            answerButtons[i]->color(COLOR_GOOD);
            answerButtons[i]->labelcolor(FL_WHITE);
        } else if (i + 1 == option) {
            answerButtons[i]->color(COLOR_BAD);
            answerButtons[i]->labelcolor(FL_WHITE);
        }
    }

    bool wasInReview = q.inReview;
    recordAnswer(module, q, ok);      // same function as the console version
    if (ok && wasInReview && !q.inReview) {
        feedbackText = "Correct!  This question is mastered and leaves Mistake review.";
    } else if (ok) {
        feedbackText = "Correct!";
    } else {
        feedbackText = "Wrong. The right answer is shown in green. It goes to Mistake review.";
    }
    feedbackBox->label(feedbackText.c_str());
    feedbackBox->labelcolor(ok ? COLOR_GOOD : COLOR_BAD);

    nextButton->label(position == poolSize - 1 ? "Finish" : "Next >");
    nextButton->activate();
    quizScreen->redraw();
}

void QuizApp::nextQuestion() {
    if (!answered) {
        return;
    }
    if (position < poolSize - 1) {
        position++;
        showQuestion();
        return;
    }
    // End of the quiz: save and show the result.
    saveModule(module);
    int percent = score * 100 / poolSize;
    const char* advice;
    if (percent >= 80) {
        advice = "Great job!";
    } else if (percent >= 50) {
        advice = "Not bad. Try Mistake review to fix the wrong answers.";
    } else {
        advice = "Keep practising. Read the topic in Learn mode and try again.";
    }
    fl_message("Your score: %d / %d (%d%%)\n\n%s", score, poolSize, percent, advice);
    showScreen(homeScreen);
}

// ----------------------------------------------------------------------
// Statistics
// ----------------------------------------------------------------------

void QuizApp::showStats() {
    string text = "";
    char line[200];
    snprintf(line, sizeof(line), "%-10s %-40s %6s %6s %5s\n", "Week", "Topic", "Right", "Total", "%");
    text += line;
    text += string(71, '-') + "\n";

    int weakest = -1;
    double weakestPercent = 101.0;
    int allCorrect = 0;
    int allAttempted = 0;
    for (int i = 0; i < module.topicCount; i++) {
        const Topic& t = module.topics[i];
        if (t.attempted == 0) {
            continue;
        }
        double percent = 100.0 * t.correct / t.attempted;
        string title = t.title.size() > 40 ? t.title.substr(0, 37) + "..." : t.title;
        snprintf(line, sizeof(line), "%-10s %-40s %6d %6d %4.0f%%\n",
                 t.week.c_str(), title.c_str(), t.correct, t.attempted, percent);
        text += line;
        allCorrect += t.correct;
        allAttempted += t.attempted;
        if (percent < weakestPercent) {
            weakestPercent = percent;
            weakest = i;
        }
    }

    if (allAttempted == 0) {
        text += "\nNo answers yet. Take a quiz to see your statistics.\n";
    } else {
        text += string(71, '-') + "\n";
        snprintf(line, sizeof(line), "Overall: %d / %d (%.0f%%)\n\n", allCorrect, allAttempted,
                 100.0 * allCorrect / allAttempted);
        text += line;
        text += "Weakest topic: " + module.topics[weakest].title + "\n";
        text += "Tip: open it in Learn mode, then take a test on it.\n";
    }
    statsBuffer->text(text.c_str());
    showScreen(statsScreen);
}

// ----------------------------------------------------------------------
// Admin
// ----------------------------------------------------------------------

const char* ADMIN_PASSWORD = "admin123";

void QuizApp::openAdmin() {
    const char* pw = fl_password("Admin password:", "");
    if (pw == 0) {
        return;                                 // user pressed Cancel
    }
    if (string(pw) != ADMIN_PASSWORD) {
        fl_alert("Wrong password.");
        return;
    }
    refreshAdminTopics();
    showScreen(adminScreen);
}

void QuizApp::refreshAdminTopics() {
    int keep = topicBrowser->value();
    topicBrowser->clear();
    for (int i = 0; i < module.topicCount; i++) {
        const Topic& t = module.topics[i];
        string line = string(t.covered ? "[x] " : "[ ] ") + t.week + "  " + t.title +
                      "  (" + to_string(countQuestions(module, t.id)) + ")";
        topicBrowser->add(line.c_str());
    }
    if (keep > 0) {
        topicBrowser->value(keep);
    }
    refreshAdminQuestions();
}

// Returns the index in module.topics of the selected line, or -1.
int QuizApp::selectedAdminTopic() {
    int line = topicBrowser->value();          // lines start at 1, 0 = nothing selected
    return line == 0 ? -1 : line - 1;
}

void QuizApp::refreshAdminQuestions() {
    questionBrowser->clear();
    int t = selectedAdminTopic();
    if (t == -1) {
        return;
    }
    for (int i = 0; i < module.questionCount; i++) {
        if (module.questions[i].topicId == module.topics[t].id) {
            string line = "[ID " + to_string(module.questions[i].id) + "] " + module.questions[i].text;
            // The data pointer remembers the question ID of this line.
            questionBrowser->add(line.c_str(), (void*)(long)module.questions[i].id);
        }
    }
}

void QuizApp::cbToggleCovered(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    int t = app->selectedAdminTopic();
    if (t == -1) {
        fl_message("Select a topic first.");
        return;
    }
    module.topics[t].covered = !module.topics[t].covered;
    saveModule(module);
    app->refreshAdminTopics();
}

void QuizApp::cbAddQuestion(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    int t = app->selectedAdminTopic();
    if (t == -1) {
        fl_message("Select the topic for the new question first.");
        return;
    }
    if (module.questionCount >= MAX_QUESTIONS) {
        fl_alert("Cannot add more questions.");
        return;
    }
    // Check all fields: not empty and no '|' (it separates fields in the file).
    Fl_Input* fields[NUM_OPTIONS + 1] = {app->inQuestion, app->inOption[0], app->inOption[1],
                                         app->inOption[2], app->inOption[3]};
    for (int i = 0; i < NUM_OPTIONS + 1; i++) {
        string value = fields[i]->value();
        if (value.find_first_not_of(" \t") == string::npos) {
            fl_alert("Please fill in the question and all 4 options.");
            return;
        }
        if (value.find('|') != string::npos) {
            fl_alert("The symbol '|' is not allowed.");
            return;
        }
    }

    int newId = 1;
    for (int i = 0; i < module.questionCount; i++) {
        if (module.questions[i].id >= newId) {
            newId = module.questions[i].id + 1;
        }
    }
    Question& q = module.questions[module.questionCount];
    q.id = newId;
    q.topicId = module.topics[t].id;
    q.text = app->inQuestion->value();
    for (int i = 0; i < NUM_OPTIONS; i++) {
        q.options[i] = app->inOption[i]->value();
    }
    q.correct = app->inCorrect->value() + 1;
    q.inReview = false;
    q.streak = 0;
    module.questionCount++;
    saveModule(module);

    for (int i = 0; i < NUM_OPTIONS + 1; i++) {
        fields[i]->value("");
    }
    app->refreshAdminTopics();
    fl_message("Question added with ID %d.", newId);
}

void QuizApp::cbDeleteQuestion(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    int line = app->questionBrowser->value();
    if (line == 0) {
        fl_message("Select a question first.");
        return;
    }
    int id = (int)(long)app->questionBrowser->data(line);
    int index = findQuestionIndex(module, id);
    if (index == -1) {
        return;
    }
    if (fl_choice("Delete this question?\n\n%s", "Cancel", "Delete", 0,
                  module.questions[index].text.c_str()) != 1) {
        return;
    }
    for (int i = index; i < module.questionCount - 1; i++) {
        module.questions[i] = module.questions[i + 1];   // shift the array left
    }
    module.questionCount--;
    saveModule(module);
    app->refreshAdminTopics();
}

void QuizApp::cbResetProgress(Fl_Widget*, void* d) {
    (void)d;
    if (fl_choice("Reset all statistics and Mistake review?", "Cancel", "Reset", 0) != 1) {
        return;
    }
    for (int i = 0; i < module.topicCount; i++) {
        module.topics[i].correct = 0;
        module.topics[i].attempted = 0;
    }
    for (int i = 0; i < module.questionCount; i++) {
        module.questions[i].inReview = false;
        module.questions[i].streak = 0;
    }
    saveModule(module);
    fl_message("Progress reset.");
}

// ----------------------------------------------------------------------
// Navigation and exit
// ----------------------------------------------------------------------

void QuizApp::cbHome(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    saveModule(module);
    app->showScreen(app->homeScreen);
}

void QuizApp::cbExit(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    saveModule(module);
    app->window->hide();          // when the last window is hidden, Fl::run() returns
}

// ======================================================================
// main
// ======================================================================

int main(int argc, char** argv) {
    srand((unsigned)time(0));

    string dataDir = findDataDir();
    Subject subjects[MAX_SUBJECTS];
    int subjectCount = 0;
    if (dataDir.empty() || !loadSubjects(dataDir, subjects, subjectCount) || subjectCount == 0) {
        fl_alert("Data folder not found.\nStart the program from the project folder.");
        return 1;
    }

    // The window version opens the first subject in data/subjects.txt.
    module.name = subjects[0].name;
    module.folder = subjects[0].folder;
    if (!loadModule(module)) {
        fl_alert("Could not load the files of %s.", module.name.c_str());
        return 1;
    }

    Fl::scheme("gtk+");
    QuizApp app;
    app.show(argc, argv);
    return Fl::run();
}
