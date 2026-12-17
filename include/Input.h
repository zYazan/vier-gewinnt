#ifndef INPUT_H
#define INPUT_H

#include <string>

// Kleine Hilfsfunktionen fuer sichere Konsoleneingaben.
namespace Input {

// Entfernt Leerzeichen am Anfang und Ende.
std::string trim(const std::string& text);

// Wandelt Text in eine Zahl um. false, wenn der Text keine reine Ziffernfolge ist.
bool parseInt(const std::string& text, int& result);

// Gibt den Text aus und liest eine ganze Zeile. Bei geschlossener Eingabe endet das Programm.
std::string readLine(const std::string& prompt);

// Fragt so lange, bis eine Zahl zwischen lo und hi eingegeben wurde.
int readInt(const std::string& prompt, int lo, int hi);

}

#endif