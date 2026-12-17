cmake_minimum_required(VERSION 3.16)
project(vier_gewinnt LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

# Spiellogik ohne Qt (Board, Game, Player, Highscore, SaveManager, Input)
add_library(vg_logic STATIC
    src/Board.cpp src/Game.cpp src/Player.cpp
    src/Highscore.cpp src/SaveManager.cpp src/Input.cpp)
target_include_directories(vg_logic PUBLIC include)
target_compile_options(vg_logic PRIVATE -Wall -Wextra)

# Oberflaeche (Qt 6 oder Qt 5)
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(vier_gewinnt WIN32
    src/main.cpp src/MainWindow.cpp src/BoardWidget.cpp
    include/MainWindow.h include/BoardWidget.h)
target_link_libraries(vier_gewinnt PRIVATE vg_logic Qt${QT_VERSION_MAJOR}::Widgets)

# Tests der Spiellogik: cmake --build . --target test_logic
add_executable(test_logic tests/test_logic.cpp)
target_link_libraries(test_logic PRIVATE vg_logic)
enable_testing()
add_test(NAME logic COMMAND test_logic)
