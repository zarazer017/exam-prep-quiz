#!/bin/sh
# Starts the window version from its own folder so it finds data/
cd "$(dirname "$0")" && ./quiz-gui
