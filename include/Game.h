#ifndef GAME_H
#define GAME_H

#include <string>
#include <vector>

#include "Board.h"
#include "Highscore.h"
#include "Player.h"

// Steuert den Spielablauf: Zuege abfragen, Spieler wechseln, Spielende erkennen.
class Game {
public:
    enum class Result { Finished, Paused };

private:
    std::vector<Player> players;
    Board board;
    int currentPlayer; // Index in players

    int askColumn(const Player& player) const; // 0-basierte Spalte oder -1 = zurueck ins Menue

public:
    // Neues Spiel: Symbole werden automatisch vergeben.
    explicit Game(const std::vector<std::string>& names);
    // Geladenes Spiel: Spieler, Feld und aktueller Spieler kommen aus der Datei.
    Game(const std::vector<Player>& players, const Board& board, int currentPlayer);

    Result play(Highscore& highscore);

    const std::vector<Player>& getPlayers() const;
    const Board& getBoard() const;
    int getCurrentPlayer() const;
};

#endif