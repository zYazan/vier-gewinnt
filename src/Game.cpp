#include "Game.h"

#include <iostream>

#include "Color.h"
#include "Input.h"

namespace {

const char SYMBOLS[] = {'X', 'O', '#', '@'};
const int MENU_REQUEST = -1;

}

Game::Game(const std::vector<std::string>& names)
    : board(static_cast<int>(names.size())), currentPlayer(0) {
    for (std::size_t i = 0; i < names.size(); ++i) {
        players.emplace_back(names[i], SYMBOLS[i]);
    }
}

Game::Game(const std::vector<Player>& players, const Board& board, int currentPlayer)
    : players(players), board(board), currentPlayer(currentPlayer) {}

const std::vector<Player>& Game::getPlayers() const { return players; }

const Board& Game::getBoard() const { return board; }

int Game::getCurrentPlayer() const { return currentPlayer; }

// Fragt, bis eine Zahl im Bereich 1..Spaltenanzahl eingegeben wurde. "m" bedeutet: zurueck ins Menue.
int Game::askColumn(const Player& player) const {
    const int columns = board.getColumns();
    while (true) {
        std::string label = player.getName() + " (" + std::string(1, player.getSymbol()) + ")";
        std::string prompt = Color::paint(label, player.getSymbol()) +
                             ", Spalte wählen (1-" + std::to_string(columns) +
                             ", m = Menü): ";
        std::string text = Input::trim(Input::readLine(prompt));
        if (text == "m" || text == "M") {
            return MENU_REQUEST;
        }
        int column = 0;
        if (!Input::parseInt(text, column)) {
            std::cout << "Ungültige Eingabe: Bitte eine ganze Zahl eingeben.\n";
        } else if (column < 1 || column > columns) {
            std::cout << "Die Spalte muss zwischen 1 und " << columns << " liegen.\n";
        } else {
            return column - 1;                 // intern 0-basiert
        }
    }
}

Game::Result Game::play(Highscore& highscore) {
    while (true) {
        std::cout << "\nSpieler:";
        for (const Player& p : players) {
            std::cout << "  "
                      << Color::paint(std::string(1, p.getSymbol()) + " = " + p.getName(),
                                      p.getSymbol());
        }
        std::cout << "\n";
        board.display();

        Player& player = players[currentPlayer];
        int column = askColumn(player);

        if (column == MENU_REQUEST) {
            std::cout << "Zurück zum Hauptmenü. Das Spiel ist pausiert.\n";
            return Result::Paused;
        }

        if (!board.placeToken(column, player.getSymbol())) {
            std::cout << "Diese Spalte ist voll. Bitte eine andere wählen.\n";
            continue;                          // gleicher Spieler ist nochmal dran
        }

        if (board.checkWin(player.getSymbol())) {
            board.display();
            std::string winner = player.getName() + " (" + std::string(1, player.getSymbol()) + ")";
            std::cout << "\n*** " << Color::paint(winner, player.getSymbol())
                      << " hat gewonnen! ***\n";
            player.addWin();
            highscore.addWin(player.getName());
            if (!highscore.save()) {
                std::cout << "Warnung: Der Highscore konnte nicht gespeichert werden "
                             "(existiert der Ordner data?).\n";
            }
            return Result::Finished;
        }
        if (board.isFull()) {
            board.display();
            std::cout << "\nUnentschieden: Das Spielfeld ist voll.\n";
            return Result::Finished;
        }
        currentPlayer = (currentPlayer + 1) % static_cast<int>(players.size());
    }
}