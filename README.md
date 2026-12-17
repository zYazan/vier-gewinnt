# Vier gewinnt – C++ mit Windows-Oberfläche

Objektorientiertes „Vier gewinnt" für 2 bis 4 Spieler mit grafischer Oberfläche (Win32-API, keine Zusatzbibliothek).

## Funktionen

- Hauptmenü: Neues Spiel, Spiel laden, Highscore anzeigen, Beenden
- 2–4 Spieler mit Namen (leer und doppelt wird abgelehnt); Spielfeld wächst mit: 7×6, 9×8, 11×10
- Spielstein per Mausklick auf eine Spalte (Vorschau des Steins beim Darüberfahren)
- Gewinn (horizontal, vertikal, diagonal – die Gewinnreihe wird markiert) und Unentschieden werden erkannt
- Volle Spalten werden abgelehnt, der Spieler bleibt dran
- **Menü am Spielende:** Sieg im Highscore speichern? Spiel speichern? Neue Runde oder Hauptmenü?
- **Speichern:** Alle Spielstände stehen in `data/SavedGames.txt` (jeder Eintrag wird angehängt). Speichern ist
  jederzeit über „Spiel speichern" möglich und wird beim Verlassen eines laufenden Spiels angeboten.
- **Laden:** Liste aller gespeicherten Spiele; laufende Spiele werden fortgesetzt, beendete nur angezeigt.
- Highscore in `data/highscore.txt`: Siege absteigend, bei Gleichstand alphabetisch

## Bauen und starten

Voraussetzung: g++ (MSYS2 UCRT64). Im Projektordner:

```
./build.sh
./vier_gewinnt.exe
```

Starten aus dem Projektordner, damit `data/` dort angelegt wird. Tests der Spiellogik: `./build_tests.sh`.

## Klassen

| Klasse | Verantwortlichkeit |
|---|---|
| Player | Name, Symbol, Siege |
| Board | Spielfeld, Einwurf, Gewinn-/Voll-Prüfung, Feldgröße nach Spielerzahl |
| Game | Spielregeln und Zustand (läuft / gewonnen / unentschieden), ohne Ein-/Ausgabe |
| Highscore | Siege pro Name laden, speichern, sortieren |
| SaveManager | Mehrere Spielstände in `SavedGames.txt` schreiben und geprüft lesen |
| Input | Hilfsfunktionen (trim, parseInt) |
| main.cpp | Fenster (Win32): Menü, Spieler-Einrichtung, gezeichnetes Spielfeld, Laden, Highscore |

## Format von SavedGames.txt

Jeder Eintrag: `VIERGEWINNT`, Version `2`, Titel, Status (`R` läuft / `W <Index>` gewonnen / `D` unentschieden),
Spieleranzahl, je Spieler `<Symbol> <Name>`, aktueller Spieler, `<Reihen> <Spalten>`, eine Zeile pro Feldreihe, `END`.
Beschädigte Einträge werden übersprungen und gemeldet, die übrigen bleiben ladbar.
