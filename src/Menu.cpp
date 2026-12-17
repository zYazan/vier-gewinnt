#include "Menu.h"

#include <iostream>

#include "Input.h"
#include "SaveManager.h"

namespace {

const std::string SAVE_FILE = "data/savegame.txt";
const std::string HIGHSCORE_FILE = "data/highscore.txt";
const std::size_t MAX_NAME_LENGTH = 20;

}

Menu::Menu() : playerCount(0), highscore(HIGHSCORE_FILE) {
    highscore.load();   // fehlt die Datei, startet der Highscore einfach leer
}

void Menu::show() const {
    std::cout << "\n========================================\n";
    std::cout << " VIER GEWINNT - HAUPTMENÜ\n";
    std::cout << "========================================\n";
    std::cout << "1 Neues Spiel starten\n";
    std::cout << "2 Anzahl der Spieler festlegen\n";
    std::cout << "3 Spielernamen eingeben\n";
    std::cout << "4 Spiel speichern\n";
    std::cout << "5 Spiel laden\n";
    std::cout << "6 Highscore anzeigen\n";
    std::cout << "7 Laufendes Spiel fortsetzen" << (game ? " (pausiertes Spiel vorhanden)" : "")
              << "\n";
    std::cout << "0 Programm beenden\n";
    std::cout << "----------------------------------------\n";
}

void Menu::setPlayerCount() {
    int count = Input::readInt("Anzahl der Spieler (2-4): ", 2, 4);
    if (count != playerCount) {
        names.clear();                 // alte Namen passen nicht mehr
    }
    playerCount = count;
    std::cout << "Spieleranzahl: " << playerCount << "\n";
}

void Menu::enterNames() {
    if (playerCount == 0) {
        setPlayerCount();
    }
    names.clear();
    for (int i = 1; i <= playerCount; ++i) {
        while (true) {
            std::string name = Input::trim(
                Input::readLine("Name von Spieler " + std::to_string(i) + ": "));
            bool duplicate = false;
            for (const std::string& other : names) {
                if (other == name) {
                    duplicate = true;
                }
            }
            if (name.empty()) {
                std::cout << "Der Name darf nicht leer sein.\n";
            } else if (name.size() > MAX_NAME_LENGTH) {
                std::cout << "Der Name darf höchstens " << MAX_NAME_LENGTH
                          << " Zeichen haben.\n";
            } else if (duplicate) {
                std::cout << "Dieser Name ist schon vergeben.\n";
            } else {
                names.push_back(name);
                break;
            }
        }
    }
}

void Menu::startNewGame() {
    if (playerCount == 0) {
        setPlayerCount();
    }
    if (static_cast<int>(names.size()) != playerCount) {
        enterNames();
    }
    if (game) {
        std::cout << "Hinweis: Das pausierte Spiel wird durch das neue Spiel ersetzt.\n";
    }
    game = std::make_unique<Game>(names);
    runGame();
}

void Menu::resumeGame() {
    if (!game) {
        std::cout << "Es gibt kein pausiertes Spiel.\n";
        return;
    }
    runGame();
}

void Menu::runGame() {
    if (game->play(highscore) == Game::Result::Finished) {
        game.reset();                  // Spiel ist zu Ende
    }
}

void Menu::saveGame() {
    if (!game) {
        std::cout << "Es gibt kein laufendes Spiel zum Speichern.\n"
                     "Starte ein Spiel und gib im Spiel 'm' ein, um ins Menü zu wechseln.\n";
        return;
    }
    std::string error;
    if (SaveManager::save(SAVE_FILE, game->getPlayers(), game->getCurrentPlayer(),
                          game->getBoard(), error)) {
        std::cout << "Spiel wurde in '" << SAVE_FILE << "' gespeichert.\n";
    } else {
        std::cout << "Speichern fehlgeschlagen: " << error << "\n";
    }
}

void Menu::loadGame() {
    SaveData data;
    std::string error;
    if (!SaveManager::load(SAVE_FILE, data, error)) {
        std::cout << "Laden fehlgeschlagen: " << error << "\n";
        return;
    }
    // Daten sind geprueft: Spieler und Spielfeld aufbauen
    std::vector<Player> players;
    for (std::size_t i = 0; i < data.names.size(); ++i) {
        players.emplace_back(data.names[i], data.symbols[i]);
    }
    Board board(static_cast<int>(players.size()));
    for (int r = 0; r < data.rows; ++r) {
        for (int c = 0; c < data.columns; ++c) {
            board.setCell(r, c, data.gridLines[r][c]);
        }
    }
    game = std::make_unique<Game>(players, board, data.currentPlayer);
    names = data.names;
    playerCount = static_cast<int>(names.size());
    std::cout << "Spielstand geladen. Das Spiel wird fortgesetzt.\n";
    runGame();
}

void Menu::run() {
    bool running = true;
    while (running) {
        show();
        int choice = Input::readInt("Bitte Auswahl eingeben: ", 0, 7);
        switch (choice) {
            case 1: startNewGame(); break;
            case 2: setPlayerCount(); break;
            case 3: enterNames(); break;
            case 4: saveGame(); break;
            case 5: loadGame(); break;
            case 6: highscore.display(); break;
            case 7: resumeGame(); break;
            case 0: running = false; break;
        }
    }
    std::cout << "Auf Wiedersehen!\n";
}