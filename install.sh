#!/bin/sh
# Adds "Discipline" to the application menu (no root needed).
# Run once from this folder:  ./install.sh
DIR="$(cd "$(dirname "$0")" && pwd)"
APPS="$HOME/.local/share/applications"
mkdir -p "$APPS"
rm -f "$APPS/exam-prep-quiz.desktop"          # old name of the app
cat > "$APPS/discipline.desktop" <<EOD
[Desktop Entry]
Type=Application
Name=Discipline
Comment=Learn your course topics and test yourself
Exec=$DIR/run-gui.sh
Path=$DIR
Icon=accessories-dictionary
Terminal=false
Categories=Education;
EOD
chmod +x "$DIR/run-gui.sh" "$DIR/quiz-gui" 2>/dev/null
if [ -d "$HOME/Desktop" ]; then
    rm -f "$HOME/Desktop/exam-prep-quiz.desktop"
    cp "$APPS/discipline.desktop" "$HOME/Desktop/" && chmod +x "$HOME/Desktop/discipline.desktop"
fi
echo "Done: find 'Discipline' in your application menu."
