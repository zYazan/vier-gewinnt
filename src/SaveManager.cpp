#include "SaveManager.h"

#include <ctime>
#include <filesystem>
#include <fstream>

#include "Input.h"

namespace {

const std::string FILE_ID = "VIERGEWINNT";
const std::string END_MARK = "END";
const int FILE_VERSION = 2;

bool contains(const std::vector<char>& list, char ch) {
    for (char x : list) {
        if (x == ch) {
            return true;
        }
    }
    return false;
}

std::string timestamp() {
    std::time_t now = std::time(nullptr);
    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", std::localtime(&now));
    return buffer;
}

// Liest einen Eintrag (Zeilen zwischen Kennung und END). Bei Fehler: false + error.
bool parseRecord(const std::vector<std::string>& lines, SaveData& data, std::string& error) {
    std::size_t pos = 0;
    auto next = [&](std::string& line) {
        if (pos >= lines.size()) {
            error = "Der Eintrag ist unvollständig.";
            return false;
        }
        line = Input::trim(lines[pos++]);
        return true;
    };
    std::string line;

    // Kennung und Version
    if (!next(line)) return false;
    if (line != FILE_ID) {
        error = "Keine gültige Vier-gewinnt-Kennung.";
        return false;
    }
    int version = 0;
    if (!next(line)) return false;
    if (!Input::parseInt(line, version) || version != FILE_VERSION) {
        error = "Dateiformat-Version wird nicht unterstützt.";
        return false;
    }

    SaveData result;
    // Titel (frei, nur zur Anzeige)
    if (!next(result.title)) return false;

    // Status: R = laeuft, W <index> = gewonnen, D = unentschieden
    if (!next(line)) return false;
    if (line == "R") {
        result.state = Game::State::Running;
    } else if (line == "D") {
        result.state = Game::State::Draw;
    } else if (line.size() >= 3 && line[0] == 'W' && line[1] == ' ' &&
               Input::parseInt(line.substr(2), result.winner)) {
        result.state = Game::State::Won;
    } else {
        error = "Der Spielstatus ist ungültig.";
        return false;
    }

    // Spieleranzahl
    int count = 0;
    if (!next(line)) return false;
    if (!Input::parseInt(line, count) || count < 2 || count > 4) {
        error = "Die Spieleranzahl ist ungültig (erlaubt: 2 bis 4).";
        return false;
    }

    // Spieler: "<Symbol> <Name>"
    for (int i = 0; i < count; ++i) {
        if (pos >= lines.size()) {
            error = "Der Eintrag ist unvollständig.";
            return false;
        }
        const std::string& raw = lines[pos++];   // nicht trimmen: Symbol steht an Position 0
        if (raw.size() < 3 || raw[1] != ' ') {
            error = "Eine Spielerzeile ist ungültig.";
            return false;
        }
        char symbol = raw[0];
        std::string name = Input::trim(raw.substr(2));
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

    if (result.state == Game::State::Won &&
        (result.winner < 0 || result.winner >= count)) {
        error = "Der Sieger ist ungültig.";
        return false;
    }

    // Aktueller Spieler
    if (!next(line)) return false;
    if (!Input::parseInt(line, result.currentPlayer) || result.currentPlayer >= count) {
        error = "Der aktuelle Spieler ist ungültig.";
        return false;
    }

    // Spielfeldgroesse muss zur Spieleranzahl passen
    Board expected(count);
    if (!next(line)) return false;
    std::size_t space = line.find(' ');
    if (space == std::string::npos ||
        !Input::parseInt(line.substr(0, space), result.rows) ||
        !Input::parseInt(Input::trim(line.substr(space + 1)), result.columns)) {
        error = "Die Spielfeldgröße ist ungültig.";
        return false;
    }
    if (result.rows != expected.getRows() || result.columns != expected.getColumns()) {
        error = "Die Spielfeldgröße passt nicht zur Spieleranzahl.";
        return false;
    }

    // Zellen: jede Zeile hat die richtige Laenge und nur erlaubte Zeichen
    for (int r = 0; r < result.rows; ++r) {
        if (!next(line)) return false;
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

    // Steine duerfen nicht in der Luft haengen
    for (int c = 0; c < result.columns; ++c) {
        for (int r = 0; r < result.rows - 1; ++r) {
            if (result.gridLines[r][c] != Board::EMPTY &&
                result.gridLines[r + 1][c] == Board::EMPTY) {
                error = "Das Spielfeld ist ungültig (ein Spielstein schwebt).";
                return false;
            }
        }
    }

    // Ein "gewonnen"-Eintrag muss wirklich eine Gewinnreihe des Siegers enthalten
    if (result.state == Game::State::Won) {
        SaveData check = result;
        if (check.toGame().getWinLine().empty()) {
            error = "Der Sieger hat keine Gewinnreihe auf dem Spielfeld.";
            return false;
        }
    }

    data = result;
    return true;
}

}

Game SaveData::toGame() const {
    std::vector<Player> players;
    for (std::size_t i = 0; i < names.size(); ++i) {
        players.emplace_back(names[i], symbols[i]);
    }
    Board board(static_cast<int>(players.size()));
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            board.setCell(r, c, gridLines[r][c]);
        }
    }
    return Game(players, board, currentPlayer, state, winner);
}

// Dateiformat eines Eintrags (mehrere Eintraege stehen hintereinander in der Datei):
// VIERGEWINNT              <- Kennung
// 2                        <- Version des Dateiformats
// 2026-12-17 04:44 | A, B  <- Titel (Datum und Spieler, nur zur Anzeige)
// R                        <- Status: R = laeuft, W <Index> = gewonnen, D = unentschieden
// 2                        <- Spieleranzahl
// X Anna                   <- Symbol und Name pro Spieler
// O Ben
// 0                        <- aktueller Spieler (Index, beginnt bei 0)
// 6 7                      <- Reihen und Spalten
// .......                  <- eine Zeile pro Spielfeldreihe, oben beginnend
// ...
// END                      <- Ende des Eintrags
bool SaveManager::save(const std::string& filename, const Game& game, std::string& error) {
    std::filesystem::path path(filename);
    if (path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    std::ofstream out(filename, std::ios::app);
    if (!out.is_open()) {
        error = "Die Datei '" + filename + "' konnte nicht geschrieben werden.";
        return false;
    }
    const std::vector<Player>& players = game.getPlayers();
    const Board& board = game.getBoard();

    std::string title = timestamp() + " | ";
    for (std::size_t i = 0; i < players.size(); ++i) {
        title += (i ? ", " : "") + players[i].getName();
    }
    std::string status = "R";
    if (game.getState() == Game::State::Won) {
        status = "W " + std::to_string(game.getWinner());
    } else if (game.getState() == Game::State::Draw) {
        status = "D";
    }

    out << FILE_ID << "\n" << FILE_VERSION << "\n" << title << "\n" << status << "\n"
        << players.size() << "\n";
    for (const Player& p : players) {
        out << p.getSymbol() << " " << p.getName() << "\n";
    }
    out << game.getCurrentPlayer() << "\n";
    out << board.getRows() << " " << board.getColumns() << "\n";
    for (int r = 0; r < board.getRows(); ++r) {
        for (int c = 0; c < board.getColumns(); ++c) {
            out << board.getCell(r, c);
        }
        out << "\n";
    }
    out << END_MARK << "\n";
    out.flush();
    if (!out.good()) {
        error = "Beim Schreiben der Datei ist ein Fehler aufgetreten.";
        return false;
    }
    return true;
}

bool SaveManager::loadAll(const std::string& filename, std::vector<SaveData>& saves,
                          std::string& warning, std::string& error) {
    saves.clear();
    warning.clear();
    std::ifstream in(filename);
    if (!in.is_open()) {
        error = "Die Datei '" + filename + "' wurde nicht gefunden. Es wurde noch nichts gespeichert.";
        return false;
    }

    std::vector<std::string> record;
    std::string line;
    int recordNumber = 0;
    int skipped = 0;
    std::string lastProblem;
    bool hasContent = false;

    auto finishRecord = [&]() {
        ++recordNumber;
        SaveData data;
        std::string problem;
        if (parseRecord(record, data, problem)) {
            saves.push_back(data);
        } else {
            ++skipped;
            lastProblem = "Eintrag " + std::to_string(recordNumber) + ": " + problem;
        }
        record.clear();
        hasContent = false;
    };

    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (Input::trim(line) == END_MARK) {
            finishRecord();
        } else if (!Input::trim(line).empty() || hasContent) {
            record.push_back(line);
            hasContent = true;
        }
    }
    if (hasContent) {                       // letzter Eintrag ohne END
        finishRecord();
    }

    if (skipped > 0) {
        warning = std::to_string(skipped) + " beschädigte(r) Eintrag/Einträge wurde(n) übersprungen. " +
                  lastProblem;
    }
    if (saves.empty()) {
        error = skipped > 0 ? "Die Datei enthält keinen gültigen Spielstand. " + lastProblem
                            : "Die Datei enthält keine Spielstände.";
        return false;
    }
    return true;
}
