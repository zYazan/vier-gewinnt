#include "SaveManager.h"

#include <fstream>

#include "Input.h"

namespace {

const std::string FILE_ID = "VIERGEWINNT";
const int FILE_VERSION = 1;

// Liest die naechste Zeile. Fehlt sie, ist die Datei zu kurz (also beschaedigt).
bool nextLine(std::istream& in, std::string& line, std::string& error) {
    if (!std::getline(in, line)) {
        error = "Die Datei ist unvollständig oder beschädigt.";
        return false;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return true;
}

bool contains(const std::vector<char>& list, char ch) {
    for (char x : list) {
        if (x == ch) {
            return true;
        }
    }
    return false;
}

}

// Dateiformat (Beispiel, 2 Spieler):
// VIERGEWINNT          <- Kennung
// 1                    <- Version des Dateiformats
// 2                    <- Spieleranzahl
// X Anna               <- Symbol und Name pro Spieler
// O Ben
// 0                    <- aktueller Spieler (Index, beginnt bei 0)
// 6 7                  <- Reihen und Spalten
// .......              <- eine Zeile pro Spielfeldreihe, oben beginnend
// ...
bool SaveManager::save(const std::string& filename, const std::vector<Player>& players,
                       int currentPlayer, const Board& board, std::string& error) {
    std::ofstream out(filename);
    if (!out.is_open()) {
        error = "Die Datei '" + filename + "' konnte nicht geschrieben werden "
                "(existiert der Ordner data?).";
        return false;
    }
    out << FILE_ID << "\n" << FILE_VERSION << "\n" << players.size() << "\n";
    for (const Player& p : players) {
        out << p.getSymbol() << " " << p.getName() << "\n";
    }
    out << currentPlayer << "\n";
    out << board.getRows() << " " << board.getColumns() << "\n";
    for (int r = 0; r < board.getRows(); ++r) {
        for (int c = 0; c < board.getColumns(); ++c) {
            out << board.getCell(r, c);
        }
        out << "\n";
    }
    if (!out.good()) {
        error = "Beim Schreiben der Datei ist ein Fehler aufgetreten.";
        return false;
    }
    return true;
}

bool SaveManager::load(const std::string& filename, SaveData& data, std::string& error) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        error = "Die Datei '" + filename + "' wurde nicht gefunden.";
        return false;
    }
    std::string line;

    // 1. Kennung
    if (!nextLine(in, line, error)) return false;
    if (Input::trim(line) != FILE_ID) {
        error = "Das ist keine gültige Vier-gewinnt-Spielstanddatei.";
        return false;
    }

    // 2. Version
    int version = 0;
    if (!nextLine(in, line, error)) return false;
    if (!Input::parseInt(Input::trim(line), version)) {
        error = "Die Versionsangabe in der Datei ist ungültig.";
        return false;
    }
    if (version != FILE_VERSION) {
        error = "Dateiformat-Version " + std::to_string(version) + " wird nicht unterstützt.";
        return false;
    }

    // 3. Spieleranzahl
    int count = 0;
    if (!nextLine(in, line, error)) return false;
    if (!Input::parseInt(Input::trim(line), count) || count < 2 || count > 4) {
        error = "Die Spieleranzahl in der Datei ist ungültig (erlaubt: 2 bis 4).";
        return false;
    }

    // 4. Spieler: "<Symbol> <Name>"
    SaveData result;
    for (int i = 0; i < count; ++i) {
        if (!nextLine(in, line, error)) return false;
        if (line.size() < 3 || line[1] != ' ') {
            error = "Eine Spielerzeile in der Datei ist ungültig.";
            return false;
        }
        char symbol = line[0];
        std::string name = Input::trim(line.substr(2));
        if (symbol == ' ' || symbol == Board::EMPTY || name.empty()) {
            error = "Symbol oder Name eines Spielers ist ungültig.";
            return false;
        }
        if (contains(result.symbols, symbol)) {
            error = "Zwei Spieler haben dasselbe Symbol.";
            return false;
        }
        for (const std::string& other : result.names) {
            if (other == name) {
                error = "Zwei Spieler haben denselben Namen.";
                return false;
            }
        }
        result.names.push_back(name);
        result.symbols.push_back(symbol);
    }

    // 5. aktueller Spieler
    if (!nextLine(in, line, error)) return false;
    if (!Input::parseInt(Input::trim(line), result.currentPlayer) ||
        result.currentPlayer >= count) {
        error = "Der aktuelle Spieler in der Datei ist ungültig.";
        return false;
    }

    // 6. Spielfeldgroesse muss zur Spieleranzahl passen
    Board expected(count);
    if (!nextLine(in, line, error)) return false;
    line = Input::trim(line);
    std::size_t space = line.find(' ');
    if (space == std::string::npos ||
        !Input::parseInt(line.substr(0, space), result.rows) ||
        !Input::parseInt(Input::trim(line.substr(space + 1)), result.columns)) {
        error = "Die Spielfeldgröße in der Datei ist ungültig.";
        return false;
    }
    if (result.rows != expected.getRows() || result.columns != expected.getColumns()) {
        error = "Die Spielfeldgröße passt nicht zur Spieleranzahl.";
        return false;
    }

    // 7. Zellen: jede Zeile hat die richtige Laenge und nur erlaubte Zeichen
    for (int r = 0; r < result.rows; ++r) {
        if (!nextLine(in, line, error)) return false;
        if (static_cast<int>(line.size()) != result.columns) {
            error = "Eine Spielfeldzeile hat die falsche Länge.";
            return false;
        }
        for (char ch : line) {
            if (ch != Board::EMPTY && !contains(result.symbols, ch)) {
                error = "Das Spielfeld enthält ein unbekanntes Zeichen.";
                return false;
            }
        }
        result.gridLines.push_back(line);
    }

    // 8. Steine duerfen nicht in der Luft haengen (unter einem Stein darf kein leeres Feld sein)
    for (int c = 0; c < result.columns; ++c) {
        for (int r = 0; r < result.rows - 1; ++r) {
            if (result.gridLines[r][c] != Board::EMPTY &&
                result.gridLines[r + 1][c] == Board::EMPTY) {
                error = "Das Spielfeld ist ungültig (ein Spielstein schwebt).";
                return false;
            }
        }
    }

    data = result;
    return true;
}