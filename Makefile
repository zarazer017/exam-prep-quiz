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

# Windows .exe files, cross-compiled on Linux with MinGW-w64.
# FLTK must first be built for Windows (static) into $(FLTK_WIN).
MINGW    = x86_64-w64-mingw32-g++-posix
FLTK_WIN = fltk-win
windows:
	$(MINGW) $(CXXFLAGS) -o Discipline.exe src/gui/gui_main.cpp src/gui/ai_client.cpp $(CORE) src/final.cpp \
		-I$(FLTK_WIN)/include -L$(FLTK_WIN)/lib -mwindows -static \
		-lfltk_images -lfltk_png -lfltk_z -lfltk_jpeg -lfltk -lwinhttp -lole32 -luuid \
		-lcomctl32 -lgdi32 -lgdiplus -lws2_32 -lwinspool -lcomdlg32 -limm32
	$(MINGW) $(CXXFLAGS) -static -o Discipline-console.exe src/*.cpp

clean:
	rm -f quiz quiz-gui Discipline.exe Discipline-console.exe

.PHONY: all console gui windows clean
