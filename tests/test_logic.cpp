// Tests fuer die Spiellogik (ohne Qt). Bauen: siehe CMakeLists.txt (Ziel "test_logic").
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "Game.h"
#include "Highscore.h"
#include "SaveManager.h"

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::printf("FAIL line %d: %s\n", __LINE__, #cond); ++failures; } } while (0)

int main() {
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "vg_tests";
    fs::remove_all(dir);
    fs::create_directories(dir);

    // Feldgroessen 2/3/4 Spieler
    CHECK(Board(2).getRows() == 6 && Board(2).getColumns() == 7);
    CHECK(Board(3).getRows() == 8 && Board(3).getColumns() == 9);
    CHECK(Board(4).getRows() == 10 && Board(4).getColumns() == 11);

    // Volle Spalte wird abgelehnt, Spieler bleibt dran
    Game full({"A", "B"});
    int ok = 0;
    for (int i = 0; i < 6 && !full.isFinished(); ++i) ok += full.play(0) != Game::MoveResult::Invalid;
    int before = full.getCurrentPlayer();
    if (!full.isFinished()) {
        CHECK(full.play(0) == Game::MoveResult::Invalid);
        CHECK(full.getCurrentPlayer() == before);
    }
    CHECK(Game({"A", "B"}).play(7) == Game::MoveResult::Invalid);

    // Gewinn vertikal (A: Spalte 0, B: Spalte 1)
    Game v({"A", "B"});
    v.play(0); v.play(1); v.play(0); v.play(1); v.play(0); v.play(1);
    CHECK(v.play(0) == Game::MoveResult::Won);
    CHECK(v.getWinner() == 0 && v.getWinLine().size() == 4 && v.isFinished());
    CHECK(v.play(3) == Game::MoveResult::Invalid);

    // Gewinn horizontal
    Game h({"A", "B"});
    h.play(0); h.play(0); h.play(1); h.play(1); h.play(2); h.play(2);
    CHECK(h.play(3) == Game::MoveResult::Won);

    // Gewinn diagonal
    Board d(2);
    d.setCell(5, 0, 'X'); d.setCell(5, 1, 'O'); d.setCell(4, 1, 'X');
    d.setCell(5, 2, 'O'); d.setCell(4, 2, 'O'); d.setCell(3, 2, 'X');
    d.setCell(5, 3, 'O'); d.setCell(4, 3, 'O'); d.setCell(3, 3, 'O');
    CHECK(!d.checkWin('X'));
    d.placeToken(3, 'X');
    CHECK(d.checkWin('X'));

    // Unentschieden: Feld fuellen ohne Vierer (Spaltenmuster XXOOXX / OOXXOO ... verschoben)
    Board dr(2);
    const char* rowsPattern[6] = {"XXOXXOX", "OOXOOXO", "XXOXXOX", "OOXOOXO", "XXOXXOX", "OOXOOXO"};
    for (int r = 0; r < 6; ++r) for (int c = 0; c < 7; ++c) dr.setCell(r, c, rowsPattern[r][c]);
    CHECK(dr.isFull() && !dr.checkWin('X') && !dr.checkWin('O'));

    // Speichern und Laden: laufendes und beendetes Spiel in EINER Datei
    std::string file = (dir / "SavedGames.txt").string();
    std::string err, warn;
    CHECK(SaveManager::save(file, v, err));
    Game running({"Anna Maria", "Ben"});
    running.play(2); running.play(3);
    CHECK(SaveManager::save(file, running, err));
    std::vector<SaveData> saves;
    CHECK(SaveManager::loadAll(file, saves, warn, err));
    CHECK(saves.size() == 2 && warn.empty());
    if (saves.size() == 2) {
        Game w = saves[0].toGame();
        CHECK(w.getState() == Game::State::Won && w.getWinner() == 0 && w.getWinLine().size() == 4);
        Game r = saves[1].toGame();
        CHECK(r.getState() == Game::State::Running && r.getPlayers()[0].getName() == "Anna Maria");
        CHECK(r.getBoard().getCell(5, 2) == 'X' && r.getBoard().getCell(5, 3) == 'O');
        CHECK(r.getCurrentPlayer() == running.getCurrentPlayer());
    }

    // Fehlende Datei, beschaedigter Eintrag, leere Datei: kein Absturz, verstaendliche Meldung
    CHECK(!SaveManager::loadAll((dir / "gibtsnicht.txt").string(), saves, warn, err) && !err.empty());
    {
        std::ofstream bad(dir / "bad.txt");
        bad << "VIERGEWINNT\n2\nTitel\nR\n2\nX A\nO B\n0\n6 7\n.......\nEND\n";
    }
    CHECK(!SaveManager::loadAll((dir / "bad.txt").string(), saves, warn, err) && !err.empty());
    {
        std::ofstream mixed(dir / "mixed.txt");
        mixed << "Muell\nEND\n";
    }
    CHECK(!SaveManager::loadAll((dir / "mixed.txt").string(), saves, warn, err));
    { std::ofstream e(dir / "empty.txt"); }
    CHECK(!SaveManager::loadAll((dir / "empty.txt").string(), saves, warn, err));
    // gueltiger + beschaedigter Eintrag: der gueltige bleibt nutzbar, Warnung gesetzt
    {
        std::ofstream both(dir / "both.txt");
        both << "Muell\nEND\n";
    }
    CHECK(SaveManager::save((dir / "both.txt").string(), running, err));
    CHECK(SaveManager::loadAll((dir / "both.txt").string(), saves, warn, err) && saves.size() == 1 && !warn.empty());

    // Highscore: +1 Sieg, Sortierung, Gleichstand alphabetisch, Neustart
    std::string hsFile = (dir / "sub" / "highscore.txt").string();
    Highscore hs(hsFile);
    CHECK(!hs.load());
    hs.addWin("Mia"); hs.addWin("Mia"); hs.addWin("Zoe"); hs.addWin("Leon");
    CHECK(hs.save());
    Highscore hs2(hsFile);
    CHECK(hs2.load());
    std::vector<Highscore::Entry> s = hs2.sorted();
    CHECK(s.size() == 3 && s[0].name == "Mia" && s[0].wins == 2);
    CHECK(s[1].name == "Leon" && s[2].name == "Zoe");

    std::printf(failures == 0 ? "ALLE TESTS BESTANDEN\n" : "%d FEHLER\n", failures);
    return failures == 0 ? 0 : 1;
}
