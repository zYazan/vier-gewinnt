#ifndef INPUT_H
#define INPUT_H

#include <string>

// Kleine Hilfsfunktionen fuer Texteingaben und Dateiinhalte.
namespace Input {

// Entfernt Leerzeichen am Anfang und Ende.
std::string trim(const std::string& text);

// Wandelt Text in eine Zahl um. false, wenn der Text keine reine Ziffernfolge ist.
bool parseInt(const std::string& text, int& result);

}

#endif
