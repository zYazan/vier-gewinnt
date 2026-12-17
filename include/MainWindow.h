#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <memory>
#include <string>
#include <vector>

#include "Game.h"
#include "Highscore.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedWidget;
class BoardWidget;

// Hauptfenster: drei Seiten (Menue, Spieler-Einrichtung, Spiel) in einem QStackedWidget.
// Die Spielregeln liegen komplett in Game/Board - hier ist nur die Oberflaeche.
class MainWindow : public QMainWindow {
    Q_OBJECT

private:
    Highscore highscore;
    std::unique_ptr<Game> game;            // aktuelles Spiel, sonst nullptr
    bool viewOnly = false;                 // geladenes, bereits beendetes Spiel
    std::vector<std::string> lastNames;    // Namen der letzten Runde (Vorbelegung)

    QStackedWidget* stack = nullptr;
    QWidget* menuPage = nullptr;
    QWidget* setupPage = nullptr;
    QWidget* gamePage = nullptr;

    QComboBox* countBox = nullptr;
    QLabel* sizeLabel = nullptr;
    QLabel* setupError = nullptr;
    QLabel* nameLabels[4] = {nullptr, nullptr, nullptr, nullptr};
    QLineEdit* nameEdits[4] = {nullptr, nullptr, nullptr, nullptr};

    QLabel* statusLabel = nullptr;
    BoardWidget* boardWidget = nullptr;
    QPushButton* saveButton = nullptr;

    void buildMenuPage();
    void buildSetupPage();
    void buildGamePage();

    void updateSetupPage();
    void startFromSetup();
    void startGame(const std::vector<std::string>& names);
    void showGame();
    void updateStatus();

    void handleColumn(int column);
    void finishGame();
    bool saveCurrentGame();               // true bei Erfolg (zeigt sonst eine Fehlermeldung)
    bool confirmLeaveRunningGame();       // false = Abbrechen
    void backToMenu();

    void showHighscore();
    void loadSavedGame();

protected:
    void closeEvent(QCloseEvent* event) override;

public:
    MainWindow();
};

#endif
