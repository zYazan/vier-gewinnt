#include "Highscore.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "Input.h"

Highscore::Highscore(const std::string& filename) : filename(filename), skippedLines(0) {}

// Dateiformat: pro Zeile "<Siege> <Name>", zum Beispiel "8 Mia".
bool Highscore::load() {
    entries.clear();
    skippedLines = 0;
    std::ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }
    std::string line;
    while (std::getline(in, line)) {
        line = Input::trim(line);
        if (line.empty()) {
            continue;
        }
        std::size_t space = line.find(' ');
        int wins = 0;
        std::string name;
        if (space != std::string::npos) {
            name = Input::trim(line.substr(space + 1));
        }
        if (space == std::string::npos || name.empty() ||
            !Input::parseInt(line.substr(0, space), wins)) {
            ++skippedLines;                 // beschaedigte Zeile ueberspringen
            continue;
        }
        bool found = false;
        for (Entry& e : entries) {          // doppelte Namen zusammenfassen
            if (e.name == name) {
                e.wins += wins;
                found = true;
            }
        }
        if (!found) {
            entries.push_back({name, wins});
        }
    }
    return true;
}

bool Highscore::save() const {
    std::filesystem::path path(filename);
    if (path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    std::ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }
    for (const Entry& e : entries) {
        out << e.wins << " " << e.name << "\n";
    }
    return out.good();
}

void Highscore::addWin(const std::string& name) {
    for (Entry& e : entries) {
        if (e.name == name) {
            ++e.wins;
            return;
        }
    }
    entries.push_back({name, 1});
}

std::vector<Highscore::Entry> Highscore::sorted() const {
    std::vector<Entry> result = entries;    // Kopie, damit die Originalreihenfolge bleibt
    std::sort(result.begin(), result.end(), [](const Entry& a, const Entry& b) {
        if (a.wins != b.wins) {
            return a.wins > b.wins;         // mehr Siege zuerst
        }
        return a.name < b.name;             // Gleichstand: alphabetisch
    });
    return result;
}

int Highscore::getSkippedLines() const { return skippedLines; }
