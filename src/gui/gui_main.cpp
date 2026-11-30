// gui_main.cpp
// Window version of Discipline (Exam Prep Quiz), built with the FLTK library (www.fltk.org).
//
// It uses the SAME data structures and the SAME file loading/saving code as the
// console version (models.h, file_io.cpp, module_utils.cpp). Only the user
// interface is different: buttons and screens instead of typed numbers.
//
// Screens (each one is an Fl_Group; we show one group and hide the others):
//   Home       - choose a topic, start Learn / Quiz / Review / Statistics / Admin
//   Learn      - explanation pages with Back / Next, then "Take a test".
//                "Simple notes" switches to plain-language notes, and
//                "Ask AI" asks Claude (needs an API key, see ai_client.h)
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
#include <FL/Fl_PNG_Image.H>
#include <FL/Fl_Scroll.H>

#include <cstdlib>
#include <ctime>
#include <cstdio>
#include <string>

#include "../models.h"
#include "../file_io.h"
#include "../module_utils.h"
#include "ai_client.h"
#include "../final.h"

using namespace std;

// ---------- sizes and colours ----------
const int WIN_W = 960;
const int WIN_H = 640;
const int MAX_PAGES = 30;

// Dark navy theme with coloured accents.
const Fl_Color COLOR_BG         = fl_rgb_color(10, 18, 44);    // window background
const Fl_Color COLOR_CARD       = fl_rgb_color(24, 36, 72);    // cards and panels
const Fl_Color COLOR_CARD_HOVER = fl_rgb_color(36, 52, 100);   // card while pressed
const Fl_Color COLOR_TEXT       = fl_rgb_color(240, 244, 252); // main text
const Fl_Color COLOR_MUTED      = fl_rgb_color(150, 162, 190); // grey text
const Fl_Color COLOR_BLUE       = fl_rgb_color(59, 110, 230);
const Fl_Color COLOR_SLATE      = fl_rgb_color(70, 84, 120);
const Fl_Color COLOR_GREEN      = fl_rgb_color(134, 239, 172);  // pill colours
const Fl_Color COLOR_GREEN_DARK = fl_rgb_color(22, 140, 80);
const Fl_Color COLOR_CYAN       = fl_rgb_color(103, 232, 249);
const Fl_Color COLOR_PURPLE     = fl_rgb_color(196, 148, 255);
const Fl_Color COLOR_PINK       = fl_rgb_color(249, 168, 212);
const Fl_Color COLOR_YELLOW     = fl_rgb_color(253, 224, 120);
const Fl_Color COLOR_INDIGO     = fl_rgb_color(165, 180, 252);
const Fl_Color COLOR_GOOD       = fl_rgb_color(22, 163, 74);    // green = correct
const Fl_Color COLOR_BAD        = fl_rgb_color(220, 38, 38);    // red = wrong
const Fl_Color COLOR_ANSWER     = COLOR_CARD;
const Fl_Color COLOR_RED_PILL   = fl_rgb_color(252, 165, 165);

// The whole subject is kept here (static = not on the small stack).
static Module module;
static FinalExam exam;             // final exam problem sets (final.h)

// ======================================================================
// QuizApp: one object that owns all screens and the current state.
// ======================================================================
class QuizApp {
public:
    QuizApp();
    void show(int argc, char** argv) { window->show(argc, argv); }
    Fl_Window* mainWin() { return window; }

    // The window can be resized and maximized: FLTK stretches every widget
    // in proportion. place() puts a widget at a position given in the
    // original 960x640 layout, scaled to the current window size.
    void place(Fl_Widget* w, int x, int y, int ww, int hh) {
        double kx = (double)window->w() / WIN_W, ky = (double)window->h() / WIN_H;
        w->resize((int)(x * kx), (int)(y * ky), (int)(ww * kx), (int)(hh * ky));
        if (w->parent() != NULL) w->parent()->init_sizes();
    }

private:
    // --- window and screens ---
    Fl_Double_Window* window;
    Fl_Group* homeScreen;
    Fl_Group* learnScreen;
    Fl_Group* quizScreen;
    Fl_Group* statsScreen;
    Fl_Group* finalScreen;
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
    string pageImage[MAX_PAGES];   // picture file of each page ("" = none)
    Fl_Box* learnPicture;          // shows the picture next to the text
    Fl_PNG_Image* pictureImage;    // the picture that is loaded now
    int pageCount;
    int currentPage;
    int learnTopic;                // index in module.topics
    int learnMode;                 // 0 = lecture, 1 = simple notes, 2 = AI answer
    Fl_Button* modeButton;         // "Simple notes" / "Lecture notes"
    Fl_Button* askButton;          // "Ask AI"
    Fl_Box* learnStatus;           // small grey text next to the buttons
    string statusText;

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

    // --- final exam screen ---
    Fl_Choice* setChoice;          // which problem set
    Fl_Choice* problemChoice;      // which problem in the set
    Fl_Text_Display* finalText;
    Fl_Text_Buffer* finalBuffer;
    Fl_Box* finalPicture;
    Fl_Image* finalImage;
    Fl_Box* finalStatus;
    string finalStatusText;
    int finalSet, finalProblem;    // what is shown now
    bool showHint, showSolution, showAnswer;
    Fl_Double_Window* formulaWindow;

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
    Fl_Button* makeButton(int x, int y, int w, int h, const char* label, Fl_Callback* cb,
                          Fl_Color color);
    void makeCard(int x, int y, int w, int h, Fl_Color accent, const char* tag,
                  const char* title, const char* text, Fl_Callback* cb);
    void buildHome();
    void buildLearn();
    void buildQuiz();
    void buildStats();
    void buildFinal();
    void buildAdmin();
    void showScreen(Fl_Group* screen);

    // --- actions ---
    void refreshHome();
    void startLearn();
    void showPage();
    void loadLearnPages(int mode);
    void askAI();
    void startQuiz(int topicIndex, bool review);
    void showQuestion();
    void answer(int option);
    void nextQuestion();
    void showStats();
    void openFinal();
    void fillProblemChoice();
    void showProblem(int setIndex, int problemIndex);
    void refreshFinalText();
    void markProblem(bool solved);
    void randomProblem(bool anySet);
    void openFormulaSheet();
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
    static void cbFinal(Fl_Widget*, void* d)       { ((QuizApp*)d)->openFinal(); }
    static void cbSetChosen(Fl_Widget*, void* d);
    static void cbProblemChosen(Fl_Widget*, void* d);
    static void cbHint(Fl_Widget*, void* d);
    static void cbSolution(Fl_Widget*, void* d);
    static void cbAnswerShow(Fl_Widget*, void* d);
    static void cbGotIt(Fl_Widget*, void* d)       { ((QuizApp*)d)->markProblem(true); }
    static void cbNotYet(Fl_Widget*, void* d)      { ((QuizApp*)d)->markProblem(false); }
    static void cbRandomSet(Fl_Widget*, void* d)   { ((QuizApp*)d)->randomProblem(false); }
    static void cbRandomAll(Fl_Widget*, void* d)   { ((QuizApp*)d)->randomProblem(true); }
    static void cbFormulas(Fl_Widget*, void* d)    { ((QuizApp*)d)->openFormulaSheet(); }
    static void cbAdmin(Fl_Widget*, void* d)       { ((QuizApp*)d)->openAdmin(); }
    static void cbHome(Fl_Widget*, void* d);
    static void cbExit(Fl_Widget*, void* d);
    static void cbPrev(Fl_Widget*, void* d);
    static void cbNext(Fl_Widget*, void* d);
    static void cbLearnTest(Fl_Widget*, void* d);
    static void cbToggleNotes(Fl_Widget*, void* d);
    static void cbAskAI(Fl_Widget*, void* d)        { ((QuizApp*)d)->askAI(); }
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
    learnMode = 0;
    pictureImage = NULL;
    finalImage = NULL;
    finalSet = finalProblem = 0;
    showHint = showSolution = showAnswer = false;
    formulaWindow = NULL;
    poolSize = 0;
    position = 0;
    score = 0;
    answered = false;
    reviewMode = false;

    window = new Fl_Double_Window(WIN_W, WIN_H, "Discipline");
    window->color(COLOR_BG);
    window->callback(cbExit, this);    // closing the window saves and exits
    window->size_range(WIN_W, WIN_H);  // can grow (maximize, F11), not shrink

    buildHome();
    buildLearn();
    buildQuiz();
    buildStats();
    buildFinal();
    buildAdmin();

    window->end();
    window->resizable(window);         // maximize button works, widgets stretch
    showScreen(homeScreen);
}

// A rounded button. "color" is its background colour.
Fl_Button* QuizApp::makeButton(int x, int y, int w, int h, const char* label, Fl_Callback* cb,
                               Fl_Color color) {
    Fl_Button* b = new Fl_Button(x, y, w, h, label);
    b->box(FL_RFLAT_BOX);              // flat box with rounded corners
    b->down_box(FL_RFLAT_BOX);
    b->color(color);
    b->selection_color(fl_darker(color));
    b->labelcolor(FL_WHITE);
    b->labelsize(15);
    b->labelfont(FL_HELVETICA_BOLD);
    b->clear_visible_focus();          // no dotted focus frame
    b->callback(cb, this);
    return b;
}

// A big title in a serif font, like a heading on a web page.
static Fl_Box* makeHeading(int y, const char* text, int size) {
    Fl_Box* t = new Fl_Box(0, y, WIN_W, size + 16, text);
    t->labelcolor(COLOR_TEXT);
    t->labelsize(size);
    t->labelfont(FL_TIMES_BOLD);
    return t;
}

// Grey helper text.
static Fl_Box* makeSubtitle(int x, int y, int w, int h, const char* text) {
    Fl_Box* s = new Fl_Box(x, y, w, h, text);
    s->labelcolor(COLOR_MUTED);
    s->labelsize(14);
    s->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
    return s;
}

// One feature card on the home screen: a clickable rounded panel with a
// coloured "pill" tag, a title and a short description.
// The card itself is a button; the boxes on top do not take clicks,
// so a click anywhere on the card reaches the button.
void QuizApp::makeCard(int x, int y, int w, int h, Fl_Color accent, const char* tag,
                       const char* title, const char* text, Fl_Callback* cb) {
    Fl_Button* card = new Fl_Button(x, y, w, h);
    card->box(FL_RFLAT_BOX);
    card->down_box(FL_RFLAT_BOX);
    card->color(COLOR_CARD);
    card->selection_color(COLOR_CARD_HOVER);
    card->clear_visible_focus();
    card->callback(cb, this);

    Fl_Box* pill = new Fl_Box(x + 20, y + 20, 130, 30, tag);
    pill->box(FL_RFLAT_BOX);
    pill->color(accent);
    pill->labelcolor(fl_rgb_color(8, 20, 40));
    pill->labelfont(FL_HELVETICA_BOLD);
    pill->labelsize(14);

    Fl_Box* t = new Fl_Box(x, y + 64, w, 34, title);
    t->labelcolor(COLOR_TEXT);
    t->labelfont(FL_TIMES_BOLD);
    t->labelsize(22);

    Fl_Box* d = new Fl_Box(x + 18, y + 100, w - 36, h - 110, text);
    d->labelcolor(COLOR_MUTED);
    d->labelsize(13);
    d->align(FL_ALIGN_TOP | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
}

// Dark style for input widgets (choice, spinner, text fields, lists).
static void darkInput(Fl_Widget* w) {
    w->box(FL_RFLAT_BOX);
    w->color(COLOR_CARD);
    w->labelcolor(COLOR_MUTED);
    w->labelsize(14);
    w->selection_color(COLOR_BLUE);
}

void QuizApp::buildHome() {
    homeScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    makeHeading(28, "Discipline", 44);
    makeSubtitle(0, 92, WIN_W, 40,
                 "Learn a topic, test yourself, fix your weak spots.\n"
                 "Questions follow what your course has covered so far.");

    topicChoice = new Fl_Choice(250, 150, 420, 34, "Topic");
    darkInput(topicChoice);
    topicChoice->textcolor(COLOR_TEXT);
    topicChoice->textsize(14);

    countSpinner = new Fl_Spinner(790, 150, 70, 34, "Questions");
    darkInput(countSpinner);
    countSpinner->textcolor(COLOR_TEXT);
    countSpinner->minimum(1);
    countSpinner->maximum(50);
    countSpinner->value(10);
    countSpinner->textsize(15);

    const int cw = 280, ch = 160, gap = 16;
    const int x0 = (WIN_W - 3 * cw - 2 * gap) / 2;
    const int y1 = 196, y2 = y1 + ch + gap;
    makeCard(x0, y1, cw, ch, COLOR_GREEN, "Learn", "Learn a Topic",
             "Lecture notes or simple notes, page by page. Ask AI for a summary, then take a test.",
             cbLearn);
    makeCard(x0 + cw + gap, y1, cw, ch, COLOR_CYAN, "Test", "Topic Test",
             "Questions only from the chosen topic. Right answers turn green, wrong ones red.",
             cbQuizTopic);
    makeCard(x0 + 2 * (cw + gap), y1, cw, ch, COLOR_PURPLE, "Quiz", "Full Quiz",
             "Random questions from every topic covered so far. Get your score at the end.",
             cbQuizAll);
    makeCard(x0, y2, cw, ch, COLOR_PINK, "Review", "Mistake Review",
             "Wrong answers come back until you answer them right twice in a row.",
             cbReview);
    makeCard(x0 + cw + gap, y2, cw, ch, COLOR_YELLOW, "Stats", "Statistics",
             "Percentage of correct answers per topic, and your weakest topic.",
             cbStats);
    makeCard(x0 + 2 * (cw + gap), y2, cw, ch, COLOR_INDIGO, "Admin", "Admin Mode",
             "Mark topics as covered, add or delete questions as the semester goes on.",
             cbAdmin);

    // Wide banner card for the final exam practice.
    const int y3 = y2 + ch + gap, wide = 3 * cw + 2 * gap;
    Fl_Button* banner = new Fl_Button(x0, y3, wide, 52);
    banner->box(FL_RFLAT_BOX);
    banner->down_box(FL_RFLAT_BOX);
    banner->color(COLOR_CARD);
    banner->selection_color(COLOR_CARD_HOVER);
    banner->clear_visible_focus();
    banner->callback(cbFinal, this);
    Fl_Box* pill = new Fl_Box(x0 + 20, y3 + 11, 130, 30, "Final");
    pill->box(FL_RFLAT_BOX);
    pill->color(COLOR_RED_PILL);
    pill->labelcolor(fl_rgb_color(8, 20, 40));
    pill->labelfont(FL_HELVETICA_BOLD);
    pill->labelsize(14);
    Fl_Box* bt = new Fl_Box(x0 + 170, y3, wide - 190, 52,
        "Final Exam: practise the exam problem sets with hints and solutions");
    bt->labelcolor(COLOR_TEXT);
    bt->labelfont(FL_TIMES_BOLD);
    bt->labelsize(18);
    bt->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

    homeInfo = new Fl_Box(0, WIN_H - 32, WIN_W, 28, "");
    homeInfo->labelsize(13);
    homeInfo->labelcolor(COLOR_MUTED);

    homeScreen->end();
}

// Big text area with dark colours (used by Learn and Statistics).
static Fl_Text_Display* makeTextArea(int x, int y, int w, int h, Fl_Text_Buffer* buf) {
    Fl_Text_Display* td = new Fl_Text_Display(x, y, w, h);
    td->buffer(buf);
    td->box(FL_RFLAT_BOX);
    td->color(COLOR_CARD);
    td->textcolor(COLOR_TEXT);
    td->textfont(FL_COURIER);          // fixed-width font keeps formulas aligned
    td->textsize(15);
    td->scrollbar_width(10);
    return td;
}

void QuizApp::buildLearn() {
    learnScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    learnTitle = makeHeading(20, "", 32);

    learnBuffer = new Fl_Text_Buffer();
    learnText = makeTextArea(40, 80, WIN_W - 80, 410, learnBuffer);
    learnText->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);  // long lines wrap
    learnText->textsize(14);

    // Picture panel on the right (330 x 410, the size of the PNG files).
    learnPicture = new Fl_Box(WIN_W - 40 - 330, 80, 330, 410);
    learnPicture->box(FL_FLAT_BOX);
    learnPicture->color(COLOR_CARD);
    learnPicture->hide();

    modeButton = makeButton(40, 502, 200, 44, "Simple notes", cbToggleNotes, COLOR_GREEN_DARK);
    askButton = makeButton(250, 502, 150, 44, "Ask AI", cbAskAI, COLOR_BLUE);
    learnStatus = new Fl_Box(410, 502, WIN_W - 450, 44, "");
    learnStatus->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    learnStatus->labelcolor(COLOR_MUTED);
    learnStatus->labelsize(14);

    learnPrev = makeButton(40, 560, 130, 48, "< Back", cbPrev, COLOR_CARD);
    learnPageLabel = new Fl_Box(180, 560, 160, 48, "");
    learnPageLabel->labelcolor(COLOR_MUTED);
    learnPageLabel->labelsize(15);
    learnNext = makeButton(350, 560, 130, 48, "Next >", cbNext, COLOR_CARD);
    makeButton(560, 560, 200, 48, "Take a test", cbLearnTest, COLOR_BLUE);
    makeButton(780, 560, 140, 48, "Menu", cbHome, COLOR_SLATE);

    learnScreen->end();
}

void QuizApp::buildQuiz() {
    quizScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    quizTitle = makeHeading(20, "Quiz", 32);

    quizProgress = new Fl_Box(40, 78, WIN_W - 80, 26, "");
    quizProgress->labelsize(14);
    quizProgress->labelcolor(COLOR_MUTED);
    quizProgress->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);

    questionBox = new Fl_Box(40, 110, WIN_W - 80, 90, "");
    questionBox->box(FL_RFLAT_BOX);
    questionBox->color(COLOR_CARD);
    questionBox->labelcolor(COLOR_TEXT);
    questionBox->labelsize(19);
    questionBox->labelfont(FL_HELVETICA_BOLD);
    questionBox->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    for (int i = 0; i < NUM_OPTIONS; i++) {
        Fl_Button* b = new Fl_Button(40, 218 + i * 66, WIN_W - 80, 56, "");
        b->box(FL_RFLAT_BOX);
        b->down_box(FL_RFLAT_BOX);
        b->color(COLOR_ANSWER);
        b->selection_color(COLOR_CARD_HOVER);
        b->labelcolor(COLOR_TEXT);
        b->labelsize(16);
        b->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);
        b->clear_visible_focus();
        b->callback(cbAnswer, this);
        answerButtons[i] = b;
    }

    feedbackBox = new Fl_Box(40, 480, WIN_W - 80, 50, "");
    feedbackBox->labelsize(16);
    feedbackBox->labelfont(FL_HELVETICA_BOLD);
    feedbackBox->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE | FL_ALIGN_WRAP);

    nextButton = makeButton(600, 560, 160, 48, "Next >", cbNextQuestion, COLOR_BLUE);
    makeButton(780, 560, 140, 48, "Menu", cbHome, COLOR_SLATE);

    quizScreen->end();
}

void QuizApp::buildStats() {
    statsScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    makeHeading(20, "Your Statistics", 32);
    statsBuffer = new Fl_Text_Buffer();
    statsText = makeTextArea(40, 80, WIN_W - 80, 450, statsBuffer);
    makeButton(780, 560, 140, 48, "Menu", cbHome, COLOR_SLATE);
    statsScreen->end();
}

void QuizApp::buildAdmin() {
    adminScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    makeHeading(14, "Admin Mode", 30);

    topicBrowser = new Fl_Hold_Browser(30, 90, 440, 230, "Topics   ([x] = covered)");
    darkInput(topicBrowser);
    topicBrowser->textcolor(COLOR_TEXT);
    topicBrowser->align(FL_ALIGN_TOP_LEFT);
    topicBrowser->textsize(13);
    topicBrowser->callback(cbAdminTopicSelected, this);

    questionBrowser = new Fl_Hold_Browser(490, 90, 440, 230, "Questions of the selected topic");
    darkInput(questionBrowser);
    questionBrowser->textcolor(COLOR_TEXT);
    questionBrowser->align(FL_ALIGN_TOP_LEFT);
    questionBrowser->textsize(13);

    makeButton(30, 330, 215, 38, "Covered on / off", cbToggleCovered, COLOR_BLUE);
    makeButton(255, 330, 215, 38, "Reset progress", cbResetProgress, COLOR_SLATE);
    makeButton(490, 330, 215, 38, "Delete question", cbDeleteQuestion, COLOR_BAD);

    inQuestion = new Fl_Input(140, 390, 790, 32, "New question");
    darkInput(inQuestion);
    inQuestion->textcolor(COLOR_TEXT);
    inQuestion->cursor_color(COLOR_TEXT);
    for (int i = 0; i < NUM_OPTIONS; i++) {
        static const char* names[NUM_OPTIONS] = {"Option 1", "Option 2", "Option 3", "Option 4"};
        int col = i % 2;
        int row = i / 2;
        inOption[i] = new Fl_Input(140 + col * 420, 432 + row * 42, 370, 32, names[i]);
        darkInput(inOption[i]);
        inOption[i]->textcolor(COLOR_TEXT);
        inOption[i]->cursor_color(COLOR_TEXT);
    }
    inCorrect = new Fl_Choice(140, 518, 80, 32, "Correct");
    darkInput(inCorrect);
    inCorrect->textcolor(COLOR_TEXT);
    inCorrect->add("1|2|3|4");
    inCorrect->value(0);
    makeButton(240, 518, 260, 32, "Add question to topic", cbAddQuestion, COLOR_GREEN_DARK);

    makeButton(780, 566, 140, 42, "Menu", cbHome, COLOR_SLATE);
    adminScreen->end();
}

void QuizApp::showScreen(Fl_Group* screen) {
    homeScreen->hide();
    learnScreen->hide();
    quizScreen->hide();
    statsScreen->hide();
    adminScreen->hide();
    finalScreen->hide();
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
    learnTitle->copy_label(module.topics[learnTopic].title.c_str());
    if (findApiKey().empty()) {
        statusText = "Ask AI needs an API key (see README).";
    } else {
        statusText = "Ask AI: get a summary or ask your own question.";
    }
    learnStatus->label(statusText.c_str());
    loadLearnPages(0);
    showScreen(learnScreen);
}

// mode 0 = lecture explanation, mode 1 = simple notes.
void QuizApp::loadLearnPages(int mode) {
    int id = module.topics[learnTopic].id;
    learnMode = mode;
    if (mode == 0) {
        pageCount = loadExplanation(module, id, pages, MAX_PAGES);
        modeButton->label("Simple notes");
        if (pageCount == 0) {
            pages[0] = "There is no explanation for this topic yet.\n";
            pageCount = 1;
        }
    } else {
        pageCount = loadNotes(module, id, pages, MAX_PAGES);
        modeButton->label("Lecture notes");
        if (pageCount == 0) {
            pages[0] = "There are no simple notes for this topic yet.\n";
            pageCount = 1;
        }
    }
    for (int i = 0; i < pageCount; i++) {
        pageImage[i] = takeImageTag(pages[i]);
    }
    currentPage = 0;
    showPage();
}

void QuizApp::cbToggleNotes(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    // From the lecture go to the notes; from the notes or an AI answer go back.
    app->loadLearnPages(app->learnMode == 0 ? 1 : 0);
}

// Sends the lecture explanation and the student's question to Claude.
void QuizApp::askAI() {
    string key = findApiKey();
    if (key.empty()) {
        fl_message("Ask AI needs an Anthropic API key.\n\n"
                   "Save it in the file ~/.config/discipline/api_key\n"
                   "or set the variable ANTHROPIC_API_KEY, then open Learn again.\n\n"
                   "Without a key you can still use Simple notes (works offline).");
        return;
    }
    const char* q = fl_input("Ask a question about this topic.\n"
                             "Leave it empty to get a simple summary (conspectus).", "");
    if (q == NULL) {
        return;                        // Cancel pressed
    }
    string question = q;

    // The lecture explanation is the source material for the AI.
    string lecture[MAX_PAGES];
    int n = loadExplanation(module, module.topics[learnTopic].id, lecture, MAX_PAGES);
    string lectureText;
    for (int i = 0; i < n; i++) {
        takeImageTag(lecture[i]);
        lectureText += lecture[i] + "\n";
    }

    // Show that we are waiting. The window does not react until the answer comes.
    learnBuffer->text("Thinking... (this can take up to a minute)");
    statusText = "Waiting for the AI...";
    learnStatus->label(statusText.c_str());
    askButton->deactivate();
    window->cursor(FL_CURSOR_WAIT);
    Fl::flush();

    string answer;
    bool ok = askClaude(key, module.topics[learnTopic].title, lectureText, question, answer);

    window->cursor(FL_CURSOR_DEFAULT);
    askButton->activate();
    statusText = ok ? "AI answer. AI can make mistakes: check with the lecture."
                    : "The AI request did not work.";
    learnStatus->label(statusText.c_str());

    learnMode = 2;
    modeButton->label("Lecture notes");
    string header = question.empty() ? "AI SUMMARY\n\n" : "YOUR QUESTION: " + question + "\n\n";
    pages[0] = header + answer + "\n";
    pageImage[0] = "";
    pageCount = 1;
    currentPage = 0;
    showPage();
}

void QuizApp::showPage() {
    learnBuffer->text(pages[currentPage].c_str());

    // Picture: load the PNG of this page. With a picture the text is narrower.
    if (pictureImage != NULL) {
        learnPicture->image(NULL);
        delete pictureImage;
        pictureImage = NULL;
    }
    if (!pageImage[currentPage].empty()) {
        string path = module.folder + "/figures/" + pageImage[currentPage];
        pictureImage = new Fl_PNG_Image(path.c_str());
        if (pictureImage->fail()) {        // file missing: just show the text
            delete pictureImage;
            pictureImage = NULL;
        }
    }
    if (pictureImage != NULL) {
        learnPicture->image(pictureImage);
        learnPicture->show();
        place(learnText, 40, 80, WIN_W - 80 - 330 - 10, 410);
    } else {
        learnPicture->hide();
        place(learnText, 40, 80, WIN_W - 80, 410);
    }

    static char label[50];
    snprintf(label, sizeof(label), "Page %d of %d", currentPage + 1, pageCount);
    if (learnMode == 2) snprintf(label, sizeof(label), "AI answer");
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
        answerButtons[i]->labelcolor(COLOR_TEXT);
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
    feedbackBox->labelcolor(ok ? COLOR_GREEN : fl_rgb_color(252, 129, 129));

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
            questionBrowser->add(line.c_str(), (void*)(fl_intptr_t)module.questions[i].id);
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
    int id = (int)(fl_intptr_t)app->questionBrowser->data(line);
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


// ----------------------------------------------------------------------
// Final Exam practice
// ----------------------------------------------------------------------

void QuizApp::buildFinal() {
    finalScreen = new Fl_Group(0, 0, WIN_W, WIN_H);
    makeHeading(12, "Final Exam", 30);

    setChoice = new Fl_Choice(40, 66, 330, 34);
    darkInput(setChoice);
    setChoice->textcolor(COLOR_TEXT);
    setChoice->textsize(14);
    setChoice->callback(cbSetChosen, this);
    problemChoice = new Fl_Choice(380, 66, 100, 34);
    darkInput(problemChoice);
    problemChoice->textcolor(COLOR_TEXT);
    problemChoice->textsize(14);
    problemChoice->callback(cbProblemChosen, this);
    makeButton(490, 66, 140, 34, "Random", cbRandomSet, COLOR_BLUE);
    makeButton(640, 66, 150, 34, "Random (all)", cbRandomAll, COLOR_BLUE);
    makeButton(800, 66, 120, 34, "Formulas", cbFormulas, COLOR_SLATE);

    finalBuffer = new Fl_Text_Buffer();
    finalText = makeTextArea(40, 112, WIN_W - 80, 380, finalBuffer);
    finalText->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS, 0);
    finalText->textsize(14);
    finalPicture = new Fl_Box(WIN_W - 40 - 330, 112, 330, 380);
    finalPicture->box(FL_FLAT_BOX);
    finalPicture->color(FL_WHITE);
    finalPicture->hide();

    makeButton(40, 502, 120, 44, "Hint", cbHint, COLOR_SLATE);
    makeButton(170, 502, 140, 44, "Solution", cbSolution, COLOR_BLUE);
    makeButton(320, 502, 120, 44, "Answer", cbAnswerShow, COLOR_SLATE);
    finalStatus = new Fl_Box(450, 502, WIN_W - 490, 44, "");
    finalStatus->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    finalStatus->labelcolor(COLOR_MUTED);
    finalStatus->labelsize(14);

    makeButton(40, 560, 150, 48, "Got it", cbGotIt, COLOR_GOOD);
    makeButton(200, 560, 150, 48, "Not yet", cbNotYet, COLOR_BAD);
    makeButton(780, 560, 140, 48, "Menu", cbHome, COLOR_SLATE);
    finalScreen->end();
}

void QuizApp::openFinal() {
    if (exam.setCount == 0 && !loadFinalExam(module.folder, exam)) {
        fl_message("There are no final exam problems for this subject yet.");
        return;
    }
    setChoice->clear();
    for (int i = 0; i < exam.setCount; i++) {
        // '/' and '&' have special meaning in Fl_Choice labels, so add plain text items.
        setChoice->add("x");
        setChoice->replace(i, exam.sets[i].title.c_str());
    }
    showScreen(finalScreen);
    randomProblem(true);
}

// Fills the problem list of the chosen set.
void QuizApp::fillProblemChoice() {
    problemChoice->clear();
    const FinalSet& s = exam.sets[finalSet];
    for (int j = 0; j < s.count; j++) {
        problemChoice->add("x");
        problemChoice->replace(j, s.problems[j].id.c_str());
    }
}

void QuizApp::cbSetChosen(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    if (app->setChoice->value() >= 0) {
        app->showProblem(app->setChoice->value(), 0);
    }
}

void QuizApp::cbProblemChosen(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    if (app->problemChoice->value() >= 0) {
        app->showProblem(app->finalSet, app->problemChoice->value());
    }
}

void QuizApp::showProblem(int setIndex, int problemIndex) {
    finalSet = setIndex;
    finalProblem = problemIndex;
    showHint = showSolution = showAnswer = false;
    setChoice->value(finalSet);
    fillProblemChoice();
    problemChoice->value(finalProblem);

    // Picture of the problem (graph or circuit), if it has one.
    const FinalProblem& p = exam.sets[finalSet].problems[finalProblem];
    if (finalImage != NULL) {
        finalPicture->image(NULL);
        delete finalImage;
        finalImage = NULL;
    }
    if (!p.image.empty()) {
        string path = exam.folder + "/images/" + p.image;
        Fl_PNG_Image* png = new Fl_PNG_Image(path.c_str());
        if (png->fail()) {
            delete png;
        } else {
            finalImage = png;
        }
    }
    if (finalImage != NULL && finalImage->w() > finalImage->h()) {
        // Wide picture (a graph or a table): show it on top, full width,
        // and put the text below it.
        int maxW = WIN_W - 80, maxH = 170;
        double k = 1.0;
        if (finalImage->w() > maxW) k = (double)maxW / finalImage->w();
        if (finalImage->h() * k > maxH) k = (double)maxH / finalImage->h();
        if (k < 1.0) {
            Fl_Image* small = finalImage->copy((int)(finalImage->w() * k),
                                               (int)(finalImage->h() * k));
            delete finalImage;
            finalImage = small;
        }
        int ph = finalImage->h() + 10;
        place(finalPicture, 40, 112, WIN_W - 80, ph);
        finalPicture->image(finalImage);
        finalPicture->show();
        place(finalText, 40, 112 + ph + 6, WIN_W - 80, 380 - ph - 6);
    } else if (finalImage != NULL) {
        place(finalPicture, WIN_W - 40 - 330, 112, 330, 380);
        finalPicture->image(finalImage);
        finalPicture->show();
        place(finalText, 40, 112, WIN_W - 80 - 340, 380);
    } else {
        finalPicture->hide();
        place(finalText, 40, 112, WIN_W - 80, 380);
    }
    refreshFinalText();
}

// Builds the text: question, then the parts the student opened.
void QuizApp::refreshFinalText() {
    const FinalSet& s = exam.sets[finalSet];
    const FinalProblem& p = s.problems[finalProblem];
    string t = p.id + (p.id[0] == 'T' ? "  (theory question)" : "") + "\n\n" + p.question + "\n";
    if (!showHint && !showSolution && !showAnswer) {
        t += "\nSolve it on paper first, then open the hint, the solution or the answer.\n";
    }
    if (showHint) {
        t += "\n--- HINT ---\n" + p.hint + "\n";
    }
    if (showSolution) {
        t += "\n--- SOLUTION ---\n" + p.solution + "\n";
    }
    if (showAnswer) {
        t += "\n--- ANSWER ---\n" + p.answer + "\n";
    }
    finalBuffer->text(t.c_str());
    if (showSolution || showAnswer) {
        finalText->scroll(finalText->count_lines(0, finalBuffer->length(), true), 0);
    }

    char line[160];
    snprintf(line, sizeof(line), "Solved in this set: %d of %d.   This problem: got it %d, not yet %d",
             countSolved(s), s.count, p.solved, p.notYet);
    finalStatusText = line;
    finalStatus->label(finalStatusText.c_str());
    finalScreen->redraw();
}

void QuizApp::cbHint(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    app->showHint = true;
    app->refreshFinalText();
}

void QuizApp::cbSolution(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    app->showSolution = true;
    app->refreshFinalText();
}

void QuizApp::cbAnswerShow(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    app->showAnswer = true;
    app->refreshFinalText();
}

// "Got it" / "Not yet": save the mark, then go to the next random problem of the set.
void QuizApp::markProblem(bool solved) {
    FinalProblem& p = exam.sets[finalSet].problems[finalProblem];
    if (solved) p.solved++; else p.notYet++;
    saveFinalProgress(exam);
    randomProblem(false);
}

void QuizApp::randomProblem(bool anySet) {
    int si = 0, pi = 0;
    if (pickRandomProblem(exam, anySet ? -1 : finalSet, si, pi)) {
        showProblem(si, pi);
    }
}

// A separate window with the course formula sheet (two scrollable pages).
void QuizApp::openFormulaSheet() {
    if (formulaWindow == NULL) {
        formulaWindow = new Fl_Double_Window(940, 640, "Formula sheet");
        Fl_Scroll* scroll = new Fl_Scroll(0, 0, 940, 640);
        scroll->type(Fl_Scroll::VERTICAL_ALWAYS);
        int y = 0;
        for (int page = 1; page <= 2; page++) {
            char name[64];
            snprintf(name, sizeof(name), "/images/formula_sheet-%d.png", page);
            Fl_PNG_Image* img = new Fl_PNG_Image((exam.folder + name).c_str());
            if (img->fail()) {
                delete img;
                continue;
            }
            Fl_Box* b = new Fl_Box(10, y + 10, img->w(), img->h());
            b->image(img);
            y += img->h() + 10;
        }
        scroll->end();
        formulaWindow->end();
        formulaWindow->resizable(scroll);
    }
    formulaWindow->show();
}

void QuizApp::cbHome(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    saveModule(module);
    app->showScreen(app->homeScreen);
}

void QuizApp::cbExit(Fl_Widget*, void* d) {
    QuizApp* app = (QuizApp*)d;
    saveModule(module);
    if (exam.setCount > 0) saveFinalProgress(exam);
    if (app->formulaWindow != NULL) app->formulaWindow->hide();
    app->window->hide();          // when the last window is hidden, Fl::run() returns
}

// ======================================================================
// main
// ======================================================================

// F11 switches the main window between full screen and normal size.
static Fl_Window* mainWindow = NULL;
static int fullscreenKey(int event) {
    if (event == FL_SHORTCUT && Fl::event_key() == FL_F + 11 && mainWindow != NULL) {
        if (mainWindow->fullscreen_active()) mainWindow->fullscreen_off();
        else mainWindow->fullscreen();
        return 1;
    }
    return 0;
}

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

    Fl::scheme("gleam");
    // Text font with good Unicode coverage for formulas (x₀, ½, √, π ...).
    // If it is not installed, the system picks the closest monospace font.
#ifdef _WIN32
    Fl::set_font(FL_COURIER, "Consolas");
#else
    Fl::set_font(FL_COURIER, "DejaVu Sans Mono");
#endif
    // Dark colours for everything, including pop-up dialogs.
    Fl::background(10, 18, 44);
    Fl::background2(24, 36, 72);
    Fl::foreground(240, 244, 252);
    QuizApp app;
    app.show(argc, argv);
    mainWindow = app.mainWin();
    Fl::add_handler(fullscreenKey);    // F11 = full screen on / off
    return Fl::run();
}
