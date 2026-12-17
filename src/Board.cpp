#include "Board.h"

#include <iomanip>
#include <iostream>
#include <string>

#include "Color.h"

// Zentrale Berechnung der Feldgroesse:
// Spalten = 7 + 2 * (Spieler - 2), Reihen = 6 + 2 * (Spieler - 2)
Board::Board(int playerCount)
    : rows(6 + 2 * (playerCount - 2)),
      columns(7 + 2 * (playerCount - 2)),
      grid(rows, std::vector<char>(columns, EMPTY)) {}

int Board::getRows() const { return rows; }

int Board::getColumns() const { return columns; }

char Board::getCell(int row, int column) const {
    if (row < 0 || row >= rows || column < 0 || column >= columns) {
        return EMPTY;
    }
    return grid[row][column];
}

bool Board::setCell(int row, int column, char symbol) {
    if (row < 0 || row >= rows || column < 0 || column >= columns) {
        return false;
    }
    grid[row][column] = symbol;
    return true;
}

// Der Stein faellt in der gewaehlten Spalte auf die unterste freie Position.
// Gibt false zurueck, wenn die Spalte ungueltig oder voll ist (Feld bleibt dann unveraendert).
bool Board::placeToken(int column, char symbol) {
    if (column < 0 || column >= columns) {
        return false;
    }
    for (int r = rows - 1; r >= 0; --r) {       // von unten nach oben suchen
        if (grid[r][column] == EMPTY) {
            grid[r][column] = symbol;
            return true;
        }
    }
    return false;                               // Spalte voll
}

// Jede Zelle ist 3 Zeichen breit. setw geht hier nicht, weil die Farbcodes mitzaehlen
// wuerden. Deshalb: zwei Leerzeichen und dann das (eingefaerbte) Zeichen.
void Board::display() const {
    std::cout << "\n";
    for (int c = 1; c <= columns; ++c) {        // Spaltennummern fuer den Spieler (1-basiert)
        std::cout << std::setw(3) << c;
    }
    std::cout << "\n";
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            char cell = grid[r][c];
            std::cout << "  " << Color::paint(std::string(1, cell), cell);
        }
        std::cout << "\n";
    }
    std::cout << std::string(columns * 3, '-') << "\n";
}

// Unentschieden-Pruefung: Ist die oberste Zeile ueberall belegt, ist das Feld voll.
bool Board::isFull() const {
    for (int c = 0; c < columns; ++c) {
        if (grid[0][c] == EMPTY) {
            return false;
        }
    }
    return true;
}

// Prueft von jedem Feld aus vier Richtungen: rechts, runter, diagonal runter-rechts,
// diagonal runter-links. Die Gegenrichtungen sind damit automatisch abgedeckt.
bool Board::checkWin(char symbol) const {
    const int dRow[4] = {0, 1, 1, 1};
    const int dCol[4] = {1, 0, 1, -1};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (grid[r][c] != symbol) {
                continue;
            }
            for (int d = 0; d < 4; ++d) {
                // Liegt das vierte Feld dieser Reihe noch im Spielfeld?
                int endRow = r + 3 * dRow[d];
                int endCol = c + 3 * dCol[d];
                if (endRow < 0 || endRow >= rows || endCol < 0 || endCol >= columns) {
                    continue;
                }
                int count = 1;
                for (int k = 1; k < 4; ++k) {
                    if (grid[r + k * dRow[d]][c + k * dCol[d]] == symbol) {
                        ++count;
                    }
                }
                if (count == 4) {
                    return true;
                }
            }
        }
    }
    return false;
}