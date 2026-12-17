#ifndef PLAYER_H
#define PLAYER_H

#include <string>

// Ein Spieler: Name, Symbol und Anzahl gewonnener Spiele.
class Player {
private:
    std::string name;
    char symbol;
    int wins;

public:
    Player(const std::string& name, char symbol);

    const std::string& getName() const;
    char getSymbol() const;
    int getWins() const;
    void addWin();
};

#endif