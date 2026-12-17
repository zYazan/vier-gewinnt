#include "Color.h"
#include "Menu.h"

#ifdef _WIN32
#include <windows.h>

#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 0x0004
#endif
#endif

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   // Umlaute in der Windows-Konsole
    SetConsoleCP(CP_UTF8);

    // Farben einschalten. Klappt das nicht (z. B. Ausgabe in eine Datei umgeleitet),
    // bleiben die Farben aus und das Spiel laeuft trotzdem normal.
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    Color::enabled = GetConsoleMode(out, &mode) &&
                     SetConsoleMode(out, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
#endif

    Menu menu;
    menu.run();
    return 0;
}