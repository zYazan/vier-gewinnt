#ifndef SAVEMANAGER_H
#define SAVEMANAGER_H

#include <string>
#include <vector>

#include "Game.h"

// Ein aus der Datei gelesener (und bereits geprüfter) Spielstand.
struct SaveData {
    std::string title;                    // z. B. "2026-12-17 04:44 | Anna, Ben"
    Game::State state = Game::State::Running;
    int winner = -1;                      // Index des Siegers (nur bei State::Won)
    std::vector<std::string> names;
    std::vector<char> symbols;
    int currentPlayer = 0;
    int rows = 0;
    int columns = 0;
    std::vector<std::string> gridLines;   // eine Zeichenkette pro Spielfeldzeile

    // Baut aus den (geprueften) Daten ein Game-Objekt.
    Game toGame() const;
};

// Speichert und laedt Spielstaende in EINER Textdatei (SavedGames.txt).
// Jeder Spielstand ist ein eigener Eintrag; neue Staende werden angehaengt.
class SaveManager {
public:
    // Haengt den Spielstand an die Datei an. false bei Fehler; error enthaelt eine Meldung.
    static bool save(const std::string& filename, const Game& game, std::string& error);

    // Liest alle gueltigen Eintraege. Beschaedigte Eintraege werden uebersprungen und in
    // warning gemeldet. false, wenn die Datei fehlt oder kein gueltiger Eintrag existiert.
    static bool loadAll(const std::string& filename, std::vector<SaveData>& saves,
                        std::string& warning, std::string& error);
};

#endif
