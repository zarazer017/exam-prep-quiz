# Discipline

*Exam Prep Quiz: course project for Computer Programming (4-CPR-10-386).*

A console C++ program that helps students prepare for exams.
It **explains a topic**, **tests** the student on it, **remembers wrong answers**
and shows which topic is the **weakest**.

Each subject is a separate module with its own list of topics. A topic is marked
as *covered* or *not covered yet*, so the quiz only asks about what has already been
taught. During the semester an instructor or group leader opens Admin mode, marks new
topics as covered and adds questions. No recompiling is needed.

The first module is **Engineering Physics** (Fall 2026): 12 covered topics
(Weeks 1 to 11), 109 questions, and a short explanation for every topic.
All of this is based on the course lecture slides.

There are two versions that share the same data files and logic:

- **Window version** (`quiz-gui`): buttons, green/red answers, built with the FLTK library.
- **Console version** (`quiz`): standard C++ only, works in any terminal.

![Main screen](docs/screenshots/home.png)

## Features

| Menu item | What it does |
|---|---|
| 1. Learn a topic | Shows a short explanation of a chosen topic page by page, then offers a test on that topic |
| 2. Take a quiz | Random questions from all covered topics, 4 options each, score at the end |
| 3. Mistake review | Wrong answers come back until you answer them right **2 times in a row** |
| 4. Topic statistics | Percentage of correct answers per topic and the weakest topic |
| 5. Admin mode | Password `admin123`. Mark topics as covered, add topics, add, edit or delete questions, reset progress |
| 6. Change subject | Switch to another module listed in `data/subjects.txt` |
| 0. Save and exit | Saves statistics and mistakes to files |

Invalid input (letters, empty lines, numbers out of range, the `|` symbol in admin
text) is rejected with a message, and the program asks again.

## How to compile and run

### Linux (Arch)

```bash
sudo pacman -S gcc make fltk git      # once
git clone https://github.com/zarazer017/exam-prep-quiz
cd exam-prep-quiz
make                                  # builds ./quiz-gui and ./quiz
./quiz-gui                            # window version
./quiz                                # console version
```

Ubuntu/Debian: `sudo apt install g++ make libfltk1.3-dev`.
Without FLTK you can still build the console version: `make console`
(or `g++ -std=c++11 -o quiz src/*.cpp`).

Run the program **from the project folder** so it can find `data/`.

### Windows (PowerShell)

1. Install a compiler once: download MSYS2 from https://www.msys2.org, then in the
   "MSYS2 UCRT64" window run `pacman -S mingw-w64-ucrt-x86_64-gcc`, and add
   `C:\msys64\ucrt64\bin` to the Windows PATH.
2. In PowerShell:

```powershell
cd $HOME\Documents
git clone https://github.com/zarazer017/exam-prep-quiz
cd exam-prep-quiz
g++ -std=c++11 -o quiz.exe (Get-ChildItem src\*.cpp).FullName
.\quiz.exe
```

No git? Download the ZIP from the green **Code** button on GitHub and unzip it instead.

In Code::Blocks or Visual Studio, add all files from `src/` to one project and set
the working directory to the project folder.

## Project structure

```
src/
  main.cpp          main menu, choosing a subject
  models.h          structures: Subject, Topic, Question, Module
  input.h/.cpp      safe keyboard input (validation)
  file_io.h/.cpp    loading and saving the .txt files
  module_utils.*    helpers: find topic/question, choose a topic, record an answer
  features.h        declarations of the features below
  learn.cpp         Learn a topic
  quiz.cpp          Take a quiz
  review.cpp        Mistake review
  stats.cpp         Topic statistics
  admin.cpp         Admin mode
  gui/gui_main.cpp  window version (FLTK): class QuizApp with all screens
Makefile            make / make console / make gui
data/
  subjects.txt                  list of subjects (modules)
  physics/topics.txt            id|week|title|covered
  physics/questions.txt         id|topicId|question|A|B|C|D|correct
  physics/explanations/topic_<id>.txt   text for Learn mode, pages split by ---
  physics/stats.txt, mistakes.txt       created by the program
docs/
  test-cases.md     test table for the report
```

## Adding a new subject

1. Create `data/<folder>/topics.txt` and `data/<folder>/questions.txt` in the formats above.
2. Optionally add `data/<folder>/explanations/topic_<id>.txt`.
3. Add a line `Subject Name|<folder>` to `data/subjects.txt`.

## Sample session

```
MAIN MENU: Engineering Physics
1. Learn a topic (explanation + test)
...
Choose: 2
109 questions available.
How many questions do you want? abc
  Invalid input: please type a whole number.
How many questions do you want? 3

Question 1 of 3
A copper wire becomes half as thick (half the cross-section area). Its resistance:
  1) halves
  2) doubles
  3) stays the same
  4) becomes four times larger
Your answer (1-4): 2
  Correct!
```

## Screenshots

| Learn mode | Quiz |
|---|---|
| ![Learn](docs/screenshots/learn.png) | ![Quiz](docs/screenshots/quiz.png) |
| **Statistics** | **Admin mode** |
| ![Statistics](docs/screenshots/stats.png) | ![Admin](docs/screenshots/admin.png) |

## Acknowledgement

Parts of this code and the question bank were written with help from an AI
assistant (Claude, by Anthropic), as allowed by the course rules if acknowledged.
The window version uses the FLTK library (https://www.fltk.org, LGPL).
Physics content is based on the Engineering Physics lecture slides by
Dr. Pulat Tadjimuratov (Central Asian University, Fall 2026).
