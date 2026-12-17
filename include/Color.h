#ifndef COLOR_H
#define COLOR_H

#include <string>

// Farben fuer die Konsole (ANSI-Escape-Codes). Jedes Spielersymbol hat eine feste Farbe.
namespace Color {

// Wird in main() gesetzt: false, wenn die Konsole keine Farben kann (oder die Ausgabe umgeleitet ist).
inline bool enabled = true;

inline std::string code(char symbol) {
    switch (symbol) {
        case 'X': return "\033[91m";   // hellrot
        case 'O': return "\033[93m";   // hellgelb
        case '#': return "\033[96m";   // hellcyan
        case '@': return "\033[95m";   // hellmagenta
        case '.': return "\033[90m";   // grau (leeres Feld)
        default:  return "";
    }
}

// Gibt den Text in der Farbe des Symbols zurueck (oder unveraendert, wenn Farben aus sind).
inline std::string paint(const std::string& text, char symbol) {
    std::string c = enabled ? code(symbol) : "";
    if (c.empty()) {
        return text;
    }
    return c + text + "\033[0m";       // \033[0m = Farbe zuruecksetzen
}

}

#endif