# Vier gewinnt – C++

## Projektbeschreibung

Bei diesem Projekt handelt es sich um die Entwicklung eines objektorientierten Konsolenspiels **Vier gewinnt in C++**.

Das Spiel orientiert sich am bekannten Gesellschaftsspiel Vier gewinnt. Ziel ist es, durch geschicktes Platzieren der eigenen Spielsteine vier gleichfarbige Steine in einer horizontalen, vertikalen oder diagonalen Reihe zu verbinden.

Neben der eigentlichen Spiellogik umfasst das Projekt eine Menüführung, eine dynamische Spielfeldgröße, eine Gewinnprüfung sowie Funktionen zum Speichern und Laden von Spielständen und eine dauerhafte Highscore-Verwaltung.


## Spielfunktionen


### 1. Hauptmenü

Ein übersichtliches Hauptmenü ermöglicht den Zugriff auf sämtliche Spielfunktionen.

Geplante Menüoptionen:

1. Neues Spiel starten
2. Anzahl der Spieler festlegen
3. Spielernamen eingeben
4. Spiel speichern
5. Spiel laden
6. Highscore anzeigen
0. Programm beenden

### 2. Spielerverwaltung

- Unterstützung von 2 bis 4 menschlichen Spielern.
- Individuelle Eingabe der Spielernamen.
- Jeder Spieler erhält ein eigenes Spielsymbol.
- Automatischer Wechsel zwischen den Spielern.
- Verwaltung der gewonnenen Spiele.

### 3. Dynamisches Spielfeld

Die Spielfeldgröße passt sich automatisch an die Anzahl der Spieler an.

| Spieler | Spalten | Reihen |
|:---:|:---:|:---:|
| 2 | 7 | 6 |
| 3 | 9 | 8 |
| 4 | 11 | 10 |

Für jeden zusätzlichen Spieler werden zwei Reihen und zwei Spalten ergänzt.

### 4. Spiellogik und Gewinnprüfung

Das Programm überprüft nach jedem Spielzug, ob ein Spieler gewonnen hat.

Dabei werden vier zusammenhängende Spielsteine in folgenden Richtungen erkannt:

- Horizontal
- Vertikal
- Diagonal aufsteigend
- Diagonal absteigend

Zusätzlich werden folgende Situationen behandelt:

- Unentschieden bei vollständig gefülltem Spielfeld.
- Ungültige Eingaben.
- Bereits vollständig gefüllte Spalten.
- Verhinderung ungültiger Spielzüge.

### 5. Spielstand speichern und laden

Ein laufendes Spiel soll in einer Textdatei gespeichert und zu einem späteren Zeitpunkt fortgesetzt werden können.

Gespeichert werden unter anderem:

- Spieleranzahl und Spielernamen
- Spielersymbole
- Aktueller Spieler
- Spielfeldgröße
- Inhalt sämtlicher Spielfeldzellen
- Version des Dateiformats


## 🏗️ Objektorientierter Aufbau

Das Programm wird konsequent objektorientiert entwickelt.

Die einzelnen Aufgabenbereiche sollen auf verschiedene Klassen verteilt werden.

Geplante Klassen:

| Klasse | Verantwortlichkeit |
|---|---|
| Player | Verwaltung der Spieler und ihrer Daten |
| Board | Verwaltung und Darstellung des Spielfelds |
| Game | Steuerung des Spielablaufs und der Spielregeln |
| Menu | Darstellung und Steuerung des Hauptmenüs |
| Highscore | Verwaltung und Sortierung der Spielergebnisse |

Die genaue Klassenstruktur wird während der Entwicklung weiter ausgearbeitet.

Das Repository wird im weiteren Projektverlauf übersichtlich strukturiert.

Verzeichnisse:

- `src/` – C++-Quelldateien
- `include/` – Header-Dateien
- `data/` – Beispiel-Spielstände und gespeicherte Daten
- `docs/` – Projektdokumentation und KI-Prompts
- `tests/` – Testfälle

**Aktueller Stand:** Projektstart / Einrichtung des GitHub-Repositories.

Die Implementierung des Spiels hat noch nicht begonnen.

Geplante weitere Schritte:

1. GitHub-Repository
