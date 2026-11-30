#!/bin/sh
# Adds "Exam Prep Quiz" to the application menu (no root needed).
# Run once from this folder:  ./install.sh
DIR="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$HOME/.local/share/applications"
cat > "$HOME/.local/share/applications/exam-prep-quiz.desktop" <<EOD
[Desktop Entry]
Type=Application
Name=Exam Prep Quiz
Comment=Learn physics topics and test yourself
Exec=$DIR/run-gui.sh
Path=$DIR
Icon=accessories-dictionary
Terminal=false
Categories=Education;
EOD
chmod +x "$DIR/run-gui.sh" "$DIR/quiz-gui"
cp "$HOME/.local/share/applications/exam-prep-quiz.desktop" "$HOME/Desktop/" 2>/dev/null && chmod +x "$HOME/Desktop/exam-prep-quiz.desktop"
echo "Done: find 'Exam Prep Quiz' in your application menu."
