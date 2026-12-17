#ifndef MENU_H
#define MENU_H

#include <memory>
#include <string>
#include <vector>

#include "Game.h"
#include "Highscore.h"

// Das Hauptmenue. Merkt sich Spieleranzahl, Namen und ein eventuell pausiertes Spiel.
class Menu {
private:
    int playerCount;                  // 0 = noch nicht festgelegt
    std::vector<std::string> names;
    Highscore highscore;
    std::unique_ptr<Game> game;       // pausiertes Spiel, sonst nullptr

    void show() const;
    void setPlayerCount();
    void enterNames();
    void startNewGame();
    void resumeGame();
    void runGame();
    void saveGame();
    void loadGame();

public:
    Menu();
    void run();
};

#endif