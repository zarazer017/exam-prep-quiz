# Test cases

All tests were run on 29 Nov 2026 with g++ 13.3 (`-std=c++11 -Wall -Wextra -pedantic`, no warnings).
Re-run them on your own laptop before the demo and update the "Actual" column if needed.

| # | Feature | Input | Expected output | Actual output | Pass |
|---|---|---|---|---|---|
| 1 | Subject menu | `abc` | "Invalid input: please type a whole number", asks again | Same | Yes |
| 2 | Subject menu | `5` (only 1 subject) | "Out of range: choose a number from 1 to 1" | Same | Yes |
| 3 | Start-up | valid data | "Loaded Engineering Physics: 16 topics, 109 questions" | Same | Yes |
| 4 | Quiz | `3` questions, wrong answers | Shows the right answer, score 0 / 3 (0%) | Same | Yes |
| 5 | Quiz answer | `7` | "Out of range: choose a number from 1 to 4" | Same | Yes |
| 6 | Quiz answer | empty line | "Invalid input: please type a whole number" | Same | Yes |
| 7 | Save | exit after quiz | wrong questions saved in `mistakes.txt`, stats in `stats.txt` | Same | Yes |
| 8 | Mistake review | answer correctly once | Question stays in review (1 in a row) | Same | Yes |
| 9 | Mistake review | answer correctly a 2nd time | "This question is now mastered and leaves Mistake Review!" | Same | Yes |
| 10 | Mistake review | no mistakes | "No mistakes to review..." | Same | Yes |
| 11 | Statistics | after quizzes | Table per topic, overall %, weakest topic | Same | Yes |
| 12 | Learn | choose Week 1 | 5 pages of explanation, then offer of a test | Same | Yes |
| 13 | Learn | topic with no file / no questions | "There is no explanation for this topic yet." and "No test questions..." | Same | Yes |
| 14 | Admin | wrong password | "Wrong password. Back to the main menu." | Same | Yes |
| 15 | Admin | mark "Diodes..." as covered | Topic appears in Learn/Quiz lists, saved as `1` in `topics.txt` | Same | Yes |
| 16 | Admin add question | option text `A\|B` | "The symbol '\|' is not allowed" | Same | Yes |
| 17 | Admin add question | correct option `7` | "Out of range" | Same | Yes |
| 18 | Admin edit / delete | question ID 122 | Question changed, then removed from `questions.txt` | Same | Yes |
| 19 | Corrupted data | broken line in `questions.txt` | "Warning: questions.txt line N is not valid, skipped." Program continues | Same | Yes |
| 20 | Missing data | run from another folder | "Error: data folder not found..." and exit | Same | Yes |
| 21 | End of input | Ctrl+D / Ctrl+Z | "Input closed. Exiting." (no endless loop) | Same | Yes |
| 22 | Learn (console) | choose `2` Simple notes | Plain-language notes, "page 1 of 3" | Same | Yes |
| 23 | Learn (window) | press "Simple notes" | Notes shown, button changes to "Lecture notes" | Same | Yes |
| 24 | Ask AI | no API key | Message explaining how to add a key; app keeps working | Same | Yes |
| 25 | Ask AI | wrong API key | "The AI service returned an error (HTTP 401). The API key is not valid." | Same | Yes |
| 26 | Ask AI | valid key, empty question | Plain-language summary of the topic | Not tested yet (needs a real key) | - |
| 27 | Learn (window) | open any covered topic | Formulas like x₀, ½at², √(L/g); picture with key formula on the right | Same | Yes |
| 28 | Learn (window) | picture file deleted | Page shows text only, full width, no crash | Same | Yes |
| 29 | Learn (console) | read a page | Formulas shown, no "@image" line printed | Same | Yes |
| 30 | Final exam (console) | menu `7`, set `1`, problem `17`, then 1/2/3/4 | Shows question, hint, solution, answer; "Marked as solved", counter becomes 1 of 30 | Same | Yes |
| 31 | Final exam (window) | press "Final Exam" banner, then Hint / Solution / Answer | Parts appear under the question; Got it / Not yet saves and opens the next random problem | Same | Yes |
| 32 | Final exam (window) | press "Formulas" | Separate window with the 2-page formula sheet, scrollable | Same | Yes |
| 33 | Final exam (window) | set "Physics Data Analysis", problem P1; set "MOSFET Logic Gates", problem P23 | Wide graph is shown full width above the text; tall circuit is shown on the right | Same | Yes |
