#ifndef BOARD_H
#define BOARD_H

#include <vector>

// Das Spielfeld. Zeile 0 ist OBEN, die letzte Zeile ist UNTEN.
class Board {
public:
    static constexpr char EMPTY = '.';   // Zeichen fuer ein leeres Feld

private:
    int rows;
    int columns;
    std::vector<std::vector<char>> grid; // grid[zeile][spalte]

public:
    explicit Board(int playerCount);

    bool placeToken(int column, char symbol); // column ist 0-basiert
    void display() const;
    bool checkWin(char symbol) const;
    bool isFull() const;

    int getRows() const;
    int getColumns() const;
    char getCell(int row, int column) const;           // EMPTY bei ungueltiger Position
    bool setCell(int row, int column, char symbol);    // fuer das Laden eines Spielstands
};

#endif