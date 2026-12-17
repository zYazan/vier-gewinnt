#include "Highscore.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>

#include "Input.h"

Highscore::Highscore(const std::string& filename) : filename(filename) {}

// Dateiformat: pro Zeile "<Siege> <Name>", zum Beispiel "8 Mia".
bool Highscore::load() {
    entries.clear();
    std::ifstream in(filename);
    if (!in.is_open()) {
        return false;
    }
    int skipped = 0;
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
            ++skipped;                      // beschaedigte Zeile ueberspringen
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
    if (skipped > 0) {
        std::cout << "Hinweis: " << skipped
                  << " beschädigte Zeile(n) in der Highscore-Datei wurden ignoriert.\n";
    }
    return true;
}

bool Highscore::save() const {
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

void Highscore::display() const {
    std::cout << "\n========================================\n";
    std::cout << " HIGHSCORE\n";
    std::cout << "========================================\n";
    if (entries.empty()) {
        std::cout << "Noch keine Einträge.\n";
        return;
    }
    std::vector<Entry> sorted = entries;    // Kopie, damit die Originalreihenfolge bleibt
    std::sort(sorted.begin(), sorted.end(), [](const Entry& a, const Entry& b) {
        if (a.wins != b.wins) {
            return a.wins > b.wins;         // mehr Siege zuerst
        }
        return a.name < b.name;             // Gleichstand: alphabetisch
    });
    std::cout << std::left << std::setw(6) << "Rang" << std::setw(24) << "Spieler"
              << "Siege\n";
    int rank = 1;
    for (const Entry& e : sorted) {
        std::cout << std::left << std::setw(6) << rank << std::setw(24) << e.name
                  << e.wins << "\n";
        ++rank;
    }
}