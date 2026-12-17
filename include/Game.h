#ifndef GAME_H
#define GAME_H

#include <string>
#include <utility>
#include <vector>

#include "Board.h"
#include "Player.h"

// Die Spielregeln ohne jede Ein-/Ausgabe: Zuege ausfuehren, Spieler wechseln, Spielende erkennen.
// Die Oberflaeche (Qt) fragt nur ab und ruft play() auf.
class Game {
public:
    enum class State { Running, Won, Draw };
    enum class MoveResult { Invalid, Ok, Won, Draw };

private:
    std::vector<Player> players;
    Board board;
    int currentPlayer;   // Index in players
    State state;
    int winner;          // Index des Siegers, -1 wenn keiner
    std::vector<std::pair<int, int>> winLine;

    void updateWinLine();

public:
    // Neues Spiel: Symbole werden automatisch vergeben.
    explicit Game(const std::vector<std::string>& names);
    // Geladenes Spiel (laufend oder beendet).
    Game(const std::vector<Player>& players, const Board& board, int currentPlayer,
         State state = State::Running, int winner = -1);

    // Wirft einen Stein des aktuellen Spielers (column 0-basiert). Invalid = nichts passiert.
    MoveResult play(int column);

    const std::vector<Player>& getPlayers() const;
    const Board& getBoard() const;
    int getCurrentPlayer() const;
    State getState() const;
    int getWinner() const;
    bool isFinished() const;
    const std::vector<std::pair<int, int>>& getWinLine() const;
};

#endif
