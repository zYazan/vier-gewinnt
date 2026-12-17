#ifndef SAVEMANAGER_H
#define SAVEMANAGER_H

#include <string>
#include <vector>

#include "Board.h"
#include "Player.h"

// Die aus einer Datei gelesenen (und bereits geprueften) Daten.
struct SaveData {
    std::vector<std::string> names;
    std::vector<char> symbols;
    int currentPlayer = 0;
    int rows = 0;
    int columns = 0;
    std::vector<std::string> gridLines;   // eine Zeichenkette pro Spielfeldzeile
};

// Speichert und laedt Spielstaende als Textdatei.
class SaveManager {
public:
    // false bei Fehler; error enthaelt dann eine verstaendliche Meldung.
    static bool save(const std::string& filename, const std::vector<Player>& players,
                     int currentPlayer, const Board& board, std::string& error);
    static bool load(const std::string& filename, SaveData& data, std::string& error);
};

#endif