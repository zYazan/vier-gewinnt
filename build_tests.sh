#!/bin/bash
# Baut und startet die Tests der Spiellogik.
set -e
g++ -std=c++17 -Wall -Wextra -Iinclude tests/test_logic.cpp \
    src/Board.cpp src/Game.cpp src/Player.cpp src/Highscore.cpp src/SaveManager.cpp src/Input.cpp \
    -o test_logic.exe
./test_logic.exe
