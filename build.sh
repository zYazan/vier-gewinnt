#!/bin/bash
# Baut das Spiel mit dem g++ aus MSYS2 UCRT64 - ohne CMake und ohne Qt.
# Aufruf im Projektordner:  ./build.sh      danach:  ./vier_gewinnt.exe
set -e
g++ -std=c++17 -Wall -Wextra -Iinclude \
    src/main.cpp src/Board.cpp src/Game.cpp src/Player.cpp \
    src/Highscore.cpp src/SaveManager.cpp src/Input.cpp \
    -o vier_gewinnt.exe -mwindows -static -static-libgcc -static-libstdc++ -lgdi32 -luser32
echo "Fertig: vier_gewinnt.exe"
