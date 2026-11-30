# Build both versions of Exam Prep Quiz.
#   make          -> console version (./quiz) and window version (./quiz-gui)
#   make console  -> only the console version (standard C++, no libraries)
#   make gui      -> only the window version (needs FLTK and libcurl:
#                    sudo pacman -S fltk curl)

CXX      = g++
CXXFLAGS = -std=c++11 -Wall -O2
CORE     = src/file_io.cpp src/module_utils.cpp src/input.cpp

all: console gui

console:
	$(CXX) $(CXXFLAGS) -o quiz src/*.cpp

gui:
	$(CXX) $(CXXFLAGS) -o quiz-gui src/gui/gui_main.cpp src/gui/ai_client.cpp $(CORE) src/final.cpp \
		`fltk-config --use-images --cxxflags --ldflags` -lcurl

clean:
	rm -f quiz quiz-gui

.PHONY: all console gui clean
