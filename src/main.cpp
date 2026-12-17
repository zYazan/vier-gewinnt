// Vier gewinnt - grafische Oberflaeche mit der Win32-API (keine Zusatzbibliothek noetig).
// Die Spielregeln stehen komplett in Game/Board. Diese Datei zeichnet nur und reagiert auf Eingaben.
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include "Game.h"
#include "Highscore.h"
#include "SaveManager.h"

namespace {

const char* const SAVE_FILE = "data/SavedGames.txt";
const char* const HIGHSCORE_FILE = "data/highscore.txt";
const int MAX_NAME_LENGTH = 20;
const int TOP_BAR = 64;       // Platz fuer die Statuszeile ueber dem Spielfeld
const int BOTTOM_BAR = 66;    // Platz fuer die Buttons unter dem Spielfeld

enum Page { PAGE_MENU, PAGE_SETUP, PAGE_GAME, PAGE_LOAD, PAGE_SCORE, PAGE_COUNT };

enum ControlId {
    ID_NEW = 101, ID_LOAD, ID_SCORE, ID_QUIT,
    ID_COUNT, ID_SETUP_BACK, ID_START,
    ID_SAVE, ID_TO_MENU,
    ID_LOAD_LIST, ID_LOAD_OK, ID_LOAD_BACK,
    ID_SCORE_BACK
};

// ---------------------------------------------------------------- Hilfsfunktionen

std::wstring widen(const std::string& text) {
    if (text.empty()) {
        return L"";
    }
    int n = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], n);
    return result;
}

std::string narrow(const std::wstring& text) {
    if (text.empty()) {
        return "";
    }
    int n = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                        &result[0], n, nullptr, nullptr);
    return result;
}

std::wstring trimW(const std::wstring& text) {
    const std::wstring ws = L" \t\r\n";
    std::size_t first = text.find_first_not_of(ws);
    if (first == std::wstring::npos) {
        return L"";
    }
    std::size_t last = text.find_last_not_of(ws);
    return text.substr(first, last - first + 1);
}

std::wstring getText(HWND control) {
    int length = GetWindowTextLengthW(control);
    std::wstring text(static_cast<std::size_t>(length) + 1, L'\0');
    GetWindowTextW(control, &text[0], length + 1);
    text.resize(static_cast<std::size_t>(length));
    return text;
}

COLORREF colorFor(char symbol) {
    switch (symbol) {
        case 'X': return RGB(230, 57, 70);    // rot
        case 'O': return RGB(255, 210, 63);   // gelb
        case '#': return RGB(46, 196, 182);   // tuerkis
        case '@': return RGB(199, 125, 255);  // violett
        default:  return RGB(11, 19, 43);     // leeres Loch
    }
}

void circle(HDC dc, double cx, double cy, double r, COLORREF fill) {
    HBRUSH brush = CreateSolidBrush(fill);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    Ellipse(dc, static_cast<int>(cx - r), static_cast<int>(cy - r),
            static_cast<int>(cx + r), static_cast<int>(cy + r));
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
}

// ---------------------------------------------------------------- Programmzustand

struct App {
    HWND hwnd = nullptr;
    HFONT fontNormal = nullptr, fontTitle = nullptr, fontBig = nullptr, fontSmall = nullptr;
    HBRUSH bgBrush = nullptr;
    Page page = PAGE_MENU;
    std::vector<HWND> pageControls[PAGE_COUNT];
    std::vector<HWND> titles;

    HWND tMenu = nullptr, sMenu = nullptr, btnNew = nullptr, btnLoad = nullptr,
         btnScore = nullptr, btnQuit = nullptr;
    HWND tSetup = nullptr, lblCount = nullptr, cbCount = nullptr, lblSize = nullptr,
         lblError = nullptr, btnSetupBack = nullptr, btnStart = nullptr;
    HWND lblName[4] = {nullptr, nullptr, nullptr, nullptr};
    HWND edName[4] = {nullptr, nullptr, nullptr, nullptr};
    HWND btnSave = nullptr, btnToMenu = nullptr;
    HWND tLoad = nullptr, lbSaves = nullptr, btnLoadOk = nullptr, btnLoadBack = nullptr;
    HWND tScore = nullptr, lbScore = nullptr, btnScoreBack = nullptr;

    Highscore highscore{HIGHSCORE_FILE};
    std::unique_ptr<Game> game;            // aktuelles Spiel, sonst nullptr
    bool viewOnly = false;                 // geladenes, bereits beendetes Spiel
    std::vector<std::string> lastNames;    // Namen der letzten Runde (Vorbelegung)
    std::vector<SaveData> saves;           // Inhalt der Ladeliste
    std::vector<int> listToSave;           // Listenzeile -> Index in saves
    int hoverColumn = -1;
    bool tracking = false;
    std::wstring notice;                   // kurze Meldung unter der Statuszeile
};

App A;

void mv(HWND control, int x, int y, int w, int h) { MoveWindow(control, x, y, w, h, TRUE); }

HWND make(Page page, const wchar_t* cls, const wchar_t* text, DWORD style, int id,
          DWORD exStyle = 0) {
    HWND h = CreateWindowExW(exStyle, cls, text, WS_CHILD | style, 0, 0, 10, 10, A.hwnd,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                             GetModuleHandleW(nullptr), nullptr);
    SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(A.fontNormal), TRUE);
    A.pageControls[page].push_back(h);
    return h;
}

HWND makeButton(Page page, const wchar_t* text, int id) {
    return make(page, L"BUTTON", text, BS_PUSHBUTTON | WS_TABSTOP, id);
}

HWND makeTitle(Page page, const wchar_t* text, HFONT font) {
    HWND h = make(page, L"STATIC", text, SS_CENTER, 0);
    SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    A.titles.push_back(h);
    return h;
}

HFONT makeFont(int height, int weight) {
    return CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
}

int playerCountSelected() {
    int sel = static_cast<int>(SendMessageW(A.cbCount, CB_GETCURSEL, 0, 0));
    return (sel == CB_ERR ? 0 : sel) + 2;
}

// ---------------------------------------------------------------- Seiten ein-/ausblenden, Layout

void refineSetup() {
    int count = playerCountSelected();
    Board preview(count);
    std::wstring size = L"Spielfeld: " + std::to_wstring(preview.getColumns()) + L" × " +
                        std::to_wstring(preview.getRows()) + L" (Spalten × Reihen)";
    SetWindowTextW(A.lblSize, size.c_str());
    for (int i = 0; i < 4; ++i) {
        int mode = i < count ? SW_SHOW : SW_HIDE;
        ShowWindow(A.lblName[i], mode);
        ShowWindow(A.edName[i], mode);
    }
}

void showPage(Page page) {
    A.page = page;
    for (int p = 0; p < PAGE_COUNT; ++p) {
        for (HWND h : A.pageControls[p]) {
            ShowWindow(h, p == page ? SW_SHOW : SW_HIDE);
        }
    }
    if (page == PAGE_SETUP) {
        refineSetup();
    }
    InvalidateRect(A.hwnd, nullptr, TRUE);
}

void layout() {
    RECT rc;
    GetClientRect(A.hwnd, &rc);
    int W = rc.right, H = rc.bottom, cx = W / 2;

    // Hauptmenue
    int y = std::max(20, H / 6);
    mv(A.tMenu, 0, y, W, 64);
    mv(A.sMenu, 0, y + 64, W, 28);
    y += 120;
    for (HWND b : {A.btnNew, A.btnLoad, A.btnScore, A.btnQuit}) {
        mv(b, cx - 150, y, 300, 44);
        y += 56;
    }

    // Neues Spiel
    y = std::max(16, H / 14);
    mv(A.tSetup, 0, y, W, 64);
    y += 84;
    mv(A.lblCount, cx - 170, y + 4, 170, 24);
    mv(A.cbCount, cx + 10, y, 80, 200);
    y += 40;
    mv(A.lblSize, 0, y, W, 24);
    y += 40;
    for (int i = 0; i < 4; ++i) {
        mv(A.lblName[i], cx - 250, y + 4, 210, 24);
        mv(A.edName[i], cx - 30, y, 270, 28);
        y += 40;
    }
    mv(A.lblError, 0, y + 4, W, 24);
    y += 44;
    mv(A.btnSetupBack, cx - 170, y, 160, 42);
    mv(A.btnStart, cx + 10, y, 160, 42);

    // Spielseite
    mv(A.btnSave, cx - 190, H - BOTTOM_BAR + 12, 180, 42);
    mv(A.btnToMenu, cx + 10, H - BOTTOM_BAR + 12, 180, 42);

    // Laden
    mv(A.tLoad, 0, 16, W, 44);
    mv(A.lbSaves, 30, 76, W - 60, std::max(100, H - 160));
    mv(A.btnLoadOk, cx - 170, H - 66, 160, 42);
    mv(A.btnLoadBack, cx + 10, H - 66, 160, 42);

    // Highscore
    mv(A.tScore, 0, 16, W, 44);
    mv(A.lbScore, 30, 76, W - 60, std::max(100, H - 160));
    mv(A.btnScoreBack, cx - 80, H - 66, 160, 42);

    InvalidateRect(A.hwnd, nullptr, TRUE);
}

// ---------------------------------------------------------------- Spielablauf

bool saveCurrentGame() {
    std::string error;
    if (!SaveManager::save(SAVE_FILE, *A.game, error)) {
        MessageBoxW(A.hwnd, widen(error).c_str(), L"Speichern fehlgeschlagen", MB_OK | MB_ICONWARNING);
        return false;
    }
    return true;
}

// Fragt beim Verlassen eines laufenden Spiels, ob gespeichert werden soll. false = Abbrechen.
bool confirmLeaveRunningGame() {
    if (!A.game || A.game->isFinished() || A.viewOnly) {
        return true;
    }
    int answer = MessageBoxW(A.hwnd,
                             L"Das Spiel ist noch nicht beendet. Möchtest du es speichern, bevor du gehst?",
                             L"Spiel läuft noch", MB_YESNOCANCEL | MB_ICONQUESTION);
    if (answer == IDCANCEL) {
        return false;
    }
    if (answer == IDYES && !saveCurrentGame()) {
        return false;                      // Speichern fehlgeschlagen: lieber im Spiel bleiben
    }
    return true;
}

void showGame() {
    A.hoverColumn = -1;
    A.notice.clear();
    EnableWindow(A.btnSave, (!A.viewOnly && !A.game->isFinished()) ? TRUE : FALSE);
    showPage(PAGE_GAME);
}

void startGame(const std::vector<std::string>& names) {
    A.game = std::make_unique<Game>(names);
    A.viewOnly = false;
    showGame();
}

void backToMenu() {
    if (!confirmLeaveRunningGame()) {
        return;
    }
    A.game.reset();
    showPage(PAGE_MENU);
}

// Menue am Spielende: Highscore speichern? Spiel speichern? Neue Runde oder Hauptmenue?
void finishGame() {
    const bool won = A.game->getState() == Game::State::Won;
    const std::string winnerName = won ? A.game->getPlayers()[A.game->getWinner()].getName() : "";
    const std::wstring headline = won ? widen(winnerName) + L" hat gewonnen!"
                                      : std::wstring(L"Unentschieden: Das Spielfeld ist voll.");

    if (won) {
        int answer = MessageBoxW(A.hwnd, (headline + L"\n\nSieg im Highscore speichern?").c_str(),
                                 L"Spiel beendet", MB_YESNO | MB_ICONQUESTION);
        if (answer == IDYES) {
            A.highscore.addWin(winnerName);
            if (!A.highscore.save()) {
                MessageBoxW(A.hwnd, L"Der Highscore konnte nicht gespeichert werden.",
                            L"Highscore", MB_OK | MB_ICONWARNING);
            }
        }
    }
    std::wstring saveQuestion = L"Spiel in data/SavedGames.txt speichern?";
    if (!won) {
        saveQuestion = headline + L"\n\n" + saveQuestion;
    }
    if (MessageBoxW(A.hwnd, saveQuestion.c_str(), L"Spiel beendet", MB_YESNO | MB_ICONQUESTION) == IDYES) {
        saveCurrentGame();
    }

    int again = MessageBoxW(A.hwnd,
                            L"Neue Runde mit denselben Spielern?\n\nJa = neue Runde, Nein = Hauptmenü",
                            L"Spiel beendet", MB_YESNO | MB_ICONQUESTION);
    if (again == IDYES) {
        std::vector<std::string> names;
        for (const Player& p : A.game->getPlayers()) {
            names.push_back(p.getName());
        }
        startGame(names);                  // neue Runde mit denselben Spielern
    } else {
        A.game.reset();
        showPage(PAGE_MENU);
    }
}

void handleColumn(int column) {
    if (!A.game || A.game->isFinished() || A.viewOnly) {
        return;
    }
    Game::MoveResult result = A.game->play(column);
    if (result == Game::MoveResult::Invalid) {
        A.notice = L"Diese Spalte ist voll. Bitte eine andere wählen.";
        InvalidateRect(A.hwnd, nullptr, FALSE);
        return;
    }
    A.notice.clear();
    InvalidateRect(A.hwnd, nullptr, FALSE);
    UpdateWindow(A.hwnd);                  // Endstand sichtbar machen, bevor das Menue erscheint
    if (result != Game::MoveResult::Ok) {
        EnableWindow(A.btnSave, FALSE);
        finishGame();
    }
}

// ---------------------------------------------------------------- Neues Spiel / Laden / Highscore

void startFromSetup() {
    int count = playerCountSelected();
    std::vector<std::wstring> names;
    for (int i = 0; i < count; ++i) {
        std::wstring name = trimW(getText(A.edName[i]));
        std::wstring error;
        if (name.empty()) {
            error = L"Der Name von Spieler " + std::to_wstring(i + 1) + L" darf nicht leer sein.";
        } else if (std::find(names.begin(), names.end(), name) != names.end()) {
            error = L"Dieser Name ist schon vergeben: " + name;
        }
        if (!error.empty()) {
            SetWindowTextW(A.lblError, error.c_str());
            SetFocus(A.edName[i]);
            return;
        }
        names.push_back(name);
    }
    SetWindowTextW(A.lblError, L"");
    std::vector<std::string> utf8;
    for (const std::wstring& n : names) {
        utf8.push_back(narrow(n));
    }
    A.lastNames = utf8;
    startGame(utf8);
}

void openSetup() {
    if (A.lastNames.size() >= 2) {
        SendMessageW(A.cbCount, CB_SETCURSEL, static_cast<WPARAM>(A.lastNames.size() - 2), 0);
    }
    for (std::size_t i = 0; i < 4; ++i) {
        if (i < A.lastNames.size() && getText(A.edName[i]).empty()) {
            SetWindowTextW(A.edName[i], widen(A.lastNames[i]).c_str());   // Namen der letzten Runde
        }
    }
    SetWindowTextW(A.lblError, L"");
    showPage(PAGE_SETUP);
}

void openHighscore() {
    SendMessageW(A.lbScore, LB_RESETCONTENT, 0, 0);
    std::vector<Highscore::Entry> entries = A.highscore.sorted();
    if (entries.empty()) {
        SendMessageW(A.lbScore, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Noch keine Einträge."));
    }
    int rank = 1;
    for (const Highscore::Entry& e : entries) {
        std::wstring line = L"  " + std::to_wstring(rank) + L".    " + widen(e.name) + L"   —   " +
                            std::to_wstring(e.wins) + (e.wins == 1 ? L" Sieg" : L" Siege");
        SendMessageW(A.lbScore, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
        ++rank;
    }
    if (A.highscore.getSkippedLines() > 0) {
        std::wstring note = L"Hinweis: " + std::to_wstring(A.highscore.getSkippedLines()) +
                            L" beschädigte Zeile(n) wurden ignoriert.";
        SendMessageW(A.lbScore, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(note.c_str()));
    }
    showPage(PAGE_SCORE);
}

void openLoad() {
    std::string warning, error;
    if (!SaveManager::loadAll(SAVE_FILE, A.saves, warning, error)) {
        MessageBoxW(A.hwnd, widen(error).c_str(), L"Spiel laden", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!warning.empty()) {
        MessageBoxW(A.hwnd, widen(warning).c_str(), L"Spiel laden", MB_OK | MB_ICONWARNING);
    }
    SendMessageW(A.lbSaves, LB_RESETCONTENT, 0, 0);
    A.listToSave.clear();
    for (int i = static_cast<int>(A.saves.size()) - 1; i >= 0; --i) {   // neueste zuerst
        const SaveData& s = A.saves[static_cast<std::size_t>(i)];
        std::wstring status = L"läuft noch";
        if (s.state == Game::State::Won) {
            status = L"gewonnen von " + widen(s.names[static_cast<std::size_t>(s.winner)]);
        } else if (s.state == Game::State::Draw) {
            status = L"unentschieden";
        }
        std::wstring line = widen(s.title) + L"   [" + status + L"]";
        SendMessageW(A.lbSaves, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(line.c_str()));
        A.listToSave.push_back(i);
    }
    SendMessageW(A.lbSaves, LB_SETCURSEL, 0, 0);
    showPage(PAGE_LOAD);
}

void loadSelected() {
    int row = static_cast<int>(SendMessageW(A.lbSaves, LB_GETCURSEL, 0, 0));
    if (row == LB_ERR || row >= static_cast<int>(A.listToSave.size())) {
        MessageBoxW(A.hwnd, L"Bitte zuerst einen Spielstand auswählen.", L"Spiel laden",
                    MB_OK | MB_ICONINFORMATION);
        return;
    }
    const SaveData& data = A.saves[static_cast<std::size_t>(A.listToSave[static_cast<std::size_t>(row)])];
    A.game = std::make_unique<Game>(data.toGame());
    A.viewOnly = A.game->isFinished();     // beendete Spiele nur anschauen
    A.lastNames = data.names;
    showGame();
}

// ---------------------------------------------------------------- Zeichnen

struct Geometry {
    double cell = 0, originX = 0, originY = 0;
    bool ok = false;
};

Geometry geometry(int W, int H) {
    Geometry g;
    if (!A.game) {
        return g;
    }
    const int columns = A.game->getBoard().getColumns();
    const int rows = A.game->getBoard().getRows();
    double availH = H - TOP_BAR - BOTTOM_BAR;
    // eine zusaetzliche Zeile ueber dem Feld fuer die Vorschau des Steins
    g.cell = std::min(W / static_cast<double>(columns), availH / (rows + 1));
    g.originX = (W - g.cell * columns) / 2.0;
    g.originY = TOP_BAR + (availH - g.cell * (rows + 1)) / 2.0;
    g.ok = g.cell > 4;
    return g;
}

int columnAt(int x) {
    RECT rc;
    GetClientRect(A.hwnd, &rc);
    Geometry g = geometry(rc.right, rc.bottom);
    if (!g.ok) {
        return -1;
    }
    double rel = x - g.originX;
    if (rel < 0 || rel >= g.cell * A.game->getBoard().getColumns()) {
        return -1;
    }
    return static_cast<int>(rel / g.cell);
}

void drawStatus(HDC dc, int W) {
    std::wstring text;
    char symbol = 0;
    if (A.game->getState() == Game::State::Won) {
        const Player& p = A.game->getPlayers()[static_cast<std::size_t>(A.game->getWinner())];
        text = widen(p.getName()) + L" hat gewonnen!";
        symbol = p.getSymbol();
    } else if (A.game->getState() == Game::State::Draw) {
        text = L"Unentschieden: Das Spielfeld ist voll.";
    } else {
        const Player& p = A.game->getPlayers()[static_cast<std::size_t>(A.game->getCurrentPlayer())];
        text = widen(p.getName()) + L" ist am Zug";
        symbol = p.getSymbol();
    }
    if (A.viewOnly) {
        text += L"  (beendetes Spiel, nur Ansicht)";
    }

    SelectObject(dc, A.fontBig);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(30, 40, 60));
    SIZE size;
    GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &size);
    int dot = symbol ? 30 : 0;
    int x = (W - (size.cx + dot)) / 2;
    if (symbol) {
        circle(dc, x + 11, 22, 11, colorFor(symbol));
    }
    TextOutW(dc, x + dot, 6, text.c_str(), static_cast<int>(text.size()));

    if (!A.notice.empty()) {
        SelectObject(dc, A.fontSmall);
        SetTextColor(dc, RGB(193, 18, 31));
        RECT r = {0, 38, W, TOP_BAR};
        DrawTextW(dc, A.notice.c_str(), -1, &r, DT_CENTER | DT_SINGLELINE | DT_TOP);
    }
}

void paintGame(HDC dc, int W, int H) {
    RECT all = {0, 0, W, H};
    FillRect(dc, &all, A.bgBrush);
    if (!A.game) {
        return;
    }
    drawStatus(dc, W);

    Geometry g = geometry(W, H);
    if (!g.ok) {
        return;
    }
    const Board& board = A.game->getBoard();
    const int rows = board.getRows();
    const int columns = board.getColumns();
    const double radius = g.cell * 0.4;
    const bool canPlay = !A.viewOnly && !A.game->isFinished();

    // Vorschau: Stein des aktuellen Spielers ueber der Spalte unter der Maus
    if (canPlay && A.hoverColumn >= 0) {
        char symbol = A.game->getPlayers()[static_cast<std::size_t>(A.game->getCurrentPlayer())].getSymbol();
        circle(dc, g.originX + g.cell * (A.hoverColumn + 0.5), g.originY + g.cell * 0.5, radius,
               colorFor(symbol));
    }

    // Blaue Spielfeldtafel
    HBRUSH plate = CreateSolidBrush(RGB(29, 78, 137));
    HGDIOBJ oldBrush = SelectObject(dc, plate);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    int arc = static_cast<int>(g.cell * 0.4);
    RoundRect(dc, static_cast<int>(g.originX), static_cast<int>(g.originY + g.cell),
              static_cast<int>(g.originX + g.cell * columns), static_cast<int>(g.originY + g.cell * (rows + 1)),
              arc, arc);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(plate);

    // Aktuelle Spalte etwas heller
    if (canPlay && A.hoverColumn >= 0) {
        HBRUSH light = CreateSolidBrush(RGB(45, 102, 170));
        RECT col = {static_cast<LONG>(g.originX + g.cell * A.hoverColumn),
                    static_cast<LONG>(g.originY + g.cell),
                    static_cast<LONG>(g.originX + g.cell * (A.hoverColumn + 1)),
                    static_cast<LONG>(g.originY + g.cell * (rows + 1))};
        FillRect(dc, &col, light);
        DeleteObject(light);
    }

    // Loecher bzw. Spielsteine
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            circle(dc, g.originX + g.cell * (c + 0.5), g.originY + g.cell * (r + 1.5), radius,
                   colorFor(board.getCell(r, c)));
        }
    }

    // Gewinnreihe mit weissem Ring hervorheben
    if (!A.game->getWinLine().empty()) {
        HPEN pen = CreatePen(PS_SOLID, std::max(3, static_cast<int>(g.cell * 0.08)), RGB(255, 255, 255));
        HGDIOBJ oldP = SelectObject(dc, pen);
        HGDIOBJ oldB = SelectObject(dc, GetStockObject(NULL_BRUSH));
        for (const auto& pos : A.game->getWinLine()) {
            double cx = g.originX + g.cell * (pos.second + 0.5);
            double cy = g.originY + g.cell * (pos.first + 1.5);
            Ellipse(dc, static_cast<int>(cx - radius), static_cast<int>(cy - radius),
                    static_cast<int>(cx + radius), static_cast<int>(cy + radius));
        }
        SelectObject(dc, oldP);
        SelectObject(dc, oldB);
        DeleteObject(pen);
    }
}

void onPaint() {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(A.hwnd, &ps);
    if (A.page == PAGE_GAME) {
        RECT rc;
        GetClientRect(A.hwnd, &rc);
        // Doppelpuffer: erst in den Speicher zeichnen, dann auf einmal anzeigen (kein Flackern)
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HGDIOBJ old = SelectObject(mem, bmp);
        paintGame(mem, rc.right, rc.bottom);
        BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
        DeleteObject(bmp);
        DeleteDC(mem);
    }
    EndPaint(A.hwnd, &ps);
}

// ---------------------------------------------------------------- Fenster

void createControls() {
    A.fontNormal = makeFont(-17, FW_NORMAL);
    A.fontTitle = makeFont(-44, FW_BOLD);
    A.fontBig = makeFont(-22, FW_SEMIBOLD);
    A.fontSmall = makeFont(-16, FW_NORMAL);
    HFONT fontHeading = makeFont(-30, FW_BOLD);

    // Hauptmenue
    A.tMenu = makeTitle(PAGE_MENU, L"VIER GEWINNT", A.fontTitle);
    A.sMenu = make(PAGE_MENU, L"STATIC", L"Hauptmenü", SS_CENTER, 0);
    A.btnNew = makeButton(PAGE_MENU, L"Neues Spiel", ID_NEW);
    A.btnLoad = makeButton(PAGE_MENU, L"Spiel laden", ID_LOAD);
    A.btnScore = makeButton(PAGE_MENU, L"Highscore anzeigen", ID_SCORE);
    A.btnQuit = makeButton(PAGE_MENU, L"Programm beenden", ID_QUIT);

    // Neues Spiel
    A.tSetup = makeTitle(PAGE_SETUP, L"Neues Spiel", fontHeading);
    A.lblCount = make(PAGE_SETUP, L"STATIC", L"Anzahl der Spieler:", SS_LEFT, 0);
    A.cbCount = make(PAGE_SETUP, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ID_COUNT);
    SendMessageW(A.cbCount, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"2"));
    SendMessageW(A.cbCount, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"3"));
    SendMessageW(A.cbCount, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"4"));
    SendMessageW(A.cbCount, CB_SETCURSEL, 0, 0);
    A.lblSize = make(PAGE_SETUP, L"STATIC", L"", SS_CENTER, 0);
    for (int i = 0; i < 4; ++i) {
        std::wstring label = L"Name von Spieler " + std::to_wstring(i + 1) + L":";
        A.lblName[i] = make(PAGE_SETUP, L"STATIC", label.c_str(), SS_LEFT, 0);
        A.edName[i] = make(PAGE_SETUP, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 0, WS_EX_CLIENTEDGE);
        SendMessageW(A.edName[i], EM_LIMITTEXT, MAX_NAME_LENGTH, 0);
    }
    A.lblError = make(PAGE_SETUP, L"STATIC", L"", SS_CENTER, 0);
    A.btnSetupBack = makeButton(PAGE_SETUP, L"Zurück", ID_SETUP_BACK);
    A.btnStart = makeButton(PAGE_SETUP, L"Spiel starten", ID_START);

    // Spielseite
    A.btnSave = makeButton(PAGE_GAME, L"Spiel speichern", ID_SAVE);
    A.btnToMenu = makeButton(PAGE_GAME, L"Zum Hauptmenü", ID_TO_MENU);

    // Laden
    A.tLoad = makeTitle(PAGE_LOAD, L"Spiel laden", fontHeading);
    A.lbSaves = make(PAGE_LOAD, L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP, ID_LOAD_LIST,
                     WS_EX_CLIENTEDGE);
    A.btnLoadOk = makeButton(PAGE_LOAD, L"Laden", ID_LOAD_OK);
    A.btnLoadBack = makeButton(PAGE_LOAD, L"Zurück", ID_LOAD_BACK);

    // Highscore
    A.tScore = makeTitle(PAGE_SCORE, L"Highscore", fontHeading);
    A.lbScore = make(PAGE_SCORE, L"LISTBOX", L"", WS_VSCROLL, 0, WS_EX_CLIENTEDGE);
    A.btnScoreBack = makeButton(PAGE_SCORE, L"Zurück", ID_SCORE_BACK);
    SendMessageW(A.lbScore, WM_SETFONT, reinterpret_cast<WPARAM>(A.fontBig), TRUE);
    SendMessageW(A.lbSaves, WM_SETFONT, reinterpret_cast<WPARAM>(A.fontNormal), TRUE);
}

void onCommand(int id, int code) {
    switch (id) {
        case ID_NEW: openSetup(); break;
        case ID_LOAD: openLoad(); break;
        case ID_SCORE: openHighscore(); break;
        case ID_QUIT: SendMessageW(A.hwnd, WM_CLOSE, 0, 0); break;
        case ID_COUNT:
            if (code == CBN_SELCHANGE) {
                refineSetup();
            }
            break;
        case ID_SETUP_BACK: showPage(PAGE_MENU); break;
        case ID_START: startFromSetup(); break;
        case ID_SAVE:
            if (A.game && !A.game->isFinished() && !A.viewOnly && saveCurrentGame()) {
                A.notice = L"Spiel wurde in data/SavedGames.txt gespeichert.";
                InvalidateRect(A.hwnd, nullptr, FALSE);
            }
            break;
        case ID_TO_MENU: backToMenu(); break;
        case ID_LOAD_LIST:
            if (code == LBN_DBLCLK) {
                loadSelected();
            }
            break;
        case ID_LOAD_OK: loadSelected(); break;
        case ID_LOAD_BACK:
        case ID_SCORE_BACK: showPage(PAGE_MENU); break;
        default: break;
    }
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_CREATE:
            A.hwnd = hwnd;
            createControls();
            layout();
            showPage(PAGE_MENU);
            return 0;
        case WM_SIZE:
            if (A.hwnd) {
                layout();
            }
            return 0;
        case WM_GETMINMAXINFO: {
            auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
            info->ptMinTrackSize.x = 600;
            info->ptMinTrackSize.y = 640;
            return 0;
        }
        case WM_ERASEBKGND:
            if (A.page == PAGE_GAME) {
                return 1;                  // Spielseite zeichnet alles selbst (kein Flackern)
            }
            break;
        case WM_PAINT:
            onPaint();
            return 0;
        case WM_CTLCOLORSTATIC: {
            HDC dc = reinterpret_cast<HDC>(wParam);
            HWND control = reinterpret_cast<HWND>(lParam);
            SetBkMode(dc, OPAQUE);         // Hintergrund selbst fuellen, sonst bleibt alter Text stehen
            SetBkColor(dc, RGB(244, 246, 251));
            if (control == A.lblError) {
                SetTextColor(dc, RGB(193, 18, 31));
            } else if (std::find(A.titles.begin(), A.titles.end(), control) != A.titles.end()) {
                SetTextColor(dc, RGB(29, 78, 137));
            } else {
                SetTextColor(dc, RGB(40, 48, 66));
            }
            return reinterpret_cast<LRESULT>(A.bgBrush);
        }
        case WM_COMMAND:
            onCommand(LOWORD(wParam), HIWORD(wParam));
            return 0;
        case WM_MOUSEMOVE:
            if (A.page == PAGE_GAME && A.game && !A.viewOnly && !A.game->isFinished()) {
                int column = columnAt(GET_X_LPARAM(lParam));
                if (column != A.hoverColumn) {
                    A.hoverColumn = column;
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
                if (!A.tracking) {
                    TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, hwnd, 0};
                    TrackMouseEvent(&track);
                    A.tracking = true;
                }
            }
            return 0;
        case WM_MOUSELEAVE:
            A.tracking = false;
            A.hoverColumn = -1;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        case WM_LBUTTONDOWN:
            if (A.page == PAGE_GAME && A.game) {
                int column = columnAt(GET_X_LPARAM(lParam));
                if (column >= 0) {
                    handleColumn(column);
                }
            }
            return 0;
        case WM_CLOSE:
            if (A.page == PAGE_GAME && !confirmLeaveRunningGame()) {
                return 0;                  // Abbrechen: Fenster bleibt offen
            }
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    A.bgBrush = CreateSolidBrush(RGB(244, 246, 251));
    A.highscore.load();                    // fehlt die Datei, startet der Highscore einfach leer

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = A.bgBrush;
    wc.lpszClassName = L"VierGewinntWindow";
    if (!RegisterClassExW(&wc)) {
        MessageBoxW(nullptr, L"Das Fenster konnte nicht registriert werden.", L"Fehler", MB_OK | MB_ICONERROR);
        return 1;
    }

    HWND hwnd = CreateWindowExW(0, L"VierGewinntWindow", L"Vier gewinnt", WS_OVERLAPPEDWINDOW,
                                CW_USEDEFAULT, CW_USEDEFAULT, 900, 820, nullptr, nullptr, instance, nullptr);
    if (!hwnd) {
        MessageBoxW(nullptr, L"Das Fenster konnte nicht erstellt werden.", L"Fehler", MB_OK | MB_ICONERROR);
        return 1;
    }
    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {   // Tab-Taste zwischen den Eingabefeldern
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return static_cast<int>(msg.wParam);
}
