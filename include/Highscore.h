#ifndef HIGHSCORE_H
#define HIGHSCORE_H

#include <string>
#include <vector>

// Verwaltet die gewonnenen Spiele pro Spielername (dauerhaft in einer Textdatei).
class Highscore {
public:
    struct Entry {
        std::string name;
        int wins;
    };

private:
    std::string filename;
    std::vector<Entry> entries;
    int skippedLines;

public:
    explicit Highscore(const std::string& filename);

    bool load();               // false, wenn die Datei nicht existiert (dann ist die Liste leer)
    bool save() const;         // false, wenn die Datei nicht geschrieben werden konnte
    void addWin(const std::string& name);

    // Sortiert: Siege absteigend, bei Gleichstand alphabetisch.
    std::vector<Entry> sorted() const;
    // Anzahl beschaedigter Zeilen, die beim letzten load() ignoriert wurden.
    int getSkippedLines() const;
};

#endif
