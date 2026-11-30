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
| 1. Learn a topic | Shows a short explanation of a chosen topic page by page, then offers a test on that topic. You can switch to **Simple notes** (the same topic in plain language) |
| 2. Take a quiz | Random questions from all covered topics, 4 options each, score at the end |
| 3. Mistake review | Wrong answers come back until you answer them right **2 times in a row** |
| 4. Topic statistics | Percentage of correct answers per topic and the weakest topic |
| 5. Admin mode | Password `admin123`. Mark topics as covered, add topics, add, edit or delete questions, reset progress |
| 6. Change subject | Switch to another module listed in `data/subjects.txt` |
| 7. Final exam practice | Five problem sets from the final exam (Forces/Energy, SHM and Waves, DC and AC Circuits, Data Analysis, MOSFET Logic Gates): question with a graph or circuit picture, hint, step-by-step solution and answer. Random mode, "Got it" / "Not yet" marks, formula sheet |
| 0. Save and exit | Saves statistics and mistakes to files |

Formulas are written the way they look in a notebook (x₀, ½at², √(L/g), π, Δφ).
In the window version every Learn page also shows a small picture on the right:
a graph or a diagram with the key formula of that page.

In the window version, Learn mode also has an **Ask AI** button. It sends the topic's
lecture explanation to Claude (Anthropic's AI) and shows a plain-language summary,
or the answer to your own question. It needs an internet connection and an API key
(see below). Without a key everything else, including Simple notes, works offline.

Invalid input (letters, empty lines, numbers out of range, the `|` symbol in admin
text) is rejected with a message, and the program asks again.

## How to compile and run

### Windows (no compiler needed)

Download [Discipline-Windows.zip](https://github.com/zarazer017/exam-prep-quiz/raw/main/windows/Discipline-Windows.zip) (folder `windows/`), unzip it, and double-click `Discipline.exe`. Keep the `data` folder next to the `.exe`. The program is not signed, so Windows may say "Windows protected your PC": press "More info", then "Run anyway".

The `.exe` files are cross-compiled on Linux with MinGW-w64 (`make windows`, see the Makefile).


### Linux (Arch)

```bash
sudo pacman -S gcc make fltk curl git # once
git clone https://github.com/zarazer017/exam-prep-quiz
cd exam-prep-quiz
make                                  # builds ./quiz-gui and ./quiz
./quiz-gui                            # window version
./quiz                                # console version
```

Ubuntu/Debian: `sudo apt install g++ make libfltk1.3-dev libcurl4-openssl-dev`.
Without FLTK you can still build the console version: `make console`
(or `g++ -std=c++11 -o quiz src/*.cpp`).

Run the program **from the project folder** so it can find `data/`.

If some formula symbols show up as empty squares, install the DejaVu fonts:
`sudo pacman -S ttf-dejavu`.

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

### Setting up Ask AI (optional)

1. Create an API key at https://console.anthropic.com (requests are paid by usage).
2. Save it on your computer, **never in this repository**:

```bash
mkdir -p ~/.config/discipline
echo 'YOUR_KEY_HERE' > ~/.config/discipline/api_key
chmod 600 ~/.config/discipline/api_key
```

   Or set the environment variable `ANTHROPIC_API_KEY` instead.
3. Open Learn, press **Ask AI**, type a question or leave it empty for a summary.

The request uses the model `claude-opus-5-5`. AI answers can contain mistakes,
so check them against the lecture explanation.

## Project structure

```
src/
  main.cpp          main menu, choosing a subject
  models.h          structures: Subject, Topic, Question, Module
  input.h/.cpp      safe keyboard input (validation)
  file_io.h/.cpp    loading and saving the .txt files
  module_utils.*    helpers: find topic/question, choose a topic, record an answer
  features.h        declarations of the features below
  final.h/.cpp      Final Exam: load problem sets, progress, random choice
  final_menu.cpp    Final Exam practice (console)
  learn.cpp         Learn a topic
  quiz.cpp          Take a quiz
  review.cpp        Mistake review
  stats.cpp         Topic statistics
  admin.cpp         Admin mode
  gui/gui_main.cpp  window version (FLTK): class QuizApp with all screens
  gui/ai_client.*   Ask AI: sends a request to the Claude API with libcurl
Makefile            make / make console / make gui
data/
  subjects.txt                  list of subjects (modules)
  physics/topics.txt            id|week|title|covered
  physics/questions.txt         id|topicId|question|A|B|C|D|correct
  physics/explanations/topic_<id>.txt   text for Learn mode, pages split by ---
  physics/notes/topic_<id>.txt          simple notes (plain language), same format
  physics/figures/*.png                 pictures for Learn pages (a page starts with "@image <file>")
tools/
  make_figures.py   draws the pictures (Python + matplotlib), run once if you change them
  physics/stats.txt, mistakes.txt       created by the program
  physics/final/sets.txt                problem sets of the Final Exam tab (file|title)
  physics/final/<set>.txt               problems: ### id, --- question / hint / solution / answer
  physics/final/images/                 formula sheet and problem pictures
docs/
  test-cases.md     test table for the report
```

## Adding a new subject

1. Create `data/<folder>/topics.txt` and `data/<folder>/questions.txt` in the formats above.
2. Optionally add `data/<folder>/explanations/topic_<id>.txt` and `data/<folder>/notes/topic_<id>.txt`.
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
| **Simple notes** | |
| ![Simple notes](docs/screenshots/notes.png) | |

## Acknowledgement

Parts of this code, the question bank and the simple notes were written with help from an AI
assistant (Claude, by Anthropic), as allowed by the course rules if acknowledged.
The window version uses the FLTK library (https://www.fltk.org, LGPL) and libcurl
(https://curl.se). The Ask AI feature calls the Claude API by Anthropic.
Physics content is based on the Engineering Physics lecture slides by
Dr. Pulat Tadjimuratov (Central Asian University, Fall 2026).
