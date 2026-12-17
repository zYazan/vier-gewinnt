#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <string>
#include <vector>

// Verwaltet die gewonnenen Spiele pro Spielername (dauerhaft in einer Textdatei).
class Highscore {
private:
    struct Entry {
        std::string name;
        int wins;
    };

    std::string filename;
    std::vector<Entry> entries;

public:
    explicit Highscore(const std::string& filename);

    bool load();               // false, wenn die Datei nicht existiert (dann ist die Liste leer)
    bool save() const;         // false, wenn die Datei nicht geschrieben werden konnte
    void addWin(const std::string& name);
    void display() const;      // sortiert: Siege absteigend, bei Gleichstand alphabetisch
};

#endif