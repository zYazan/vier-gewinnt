#include "MainWindow.h"

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QStatusBar>
#include <QTableWidget>
#include <QVBoxLayout>

#include "BoardWidget.h"
#include "SaveManager.h"

namespace {

const std::string SAVE_FILE = "data/SavedGames.txt";
const std::string HIGHSCORE_FILE = "data/highscore.txt";
const int MAX_NAME_LENGTH = 20;

QString qs(const std::string& text) { return QString::fromStdString(text); }

// Farbiger Punkt + Name fuer die Statuszeile
QString coloredName(const Player& player) {
    return QString("<span style='color:%1; font-size:22px;'>&#9679;</span> <b>%2</b>")
        .arg(BoardWidget::colorFor(player.getSymbol()).name(), qs(player.getName()).toHtmlEscaped());
}

QPushButton* makeButton(const QString& text, bool primary = false) {
    auto* button = new QPushButton(text);
    button->setMinimumHeight(42);
    button->setCursor(Qt::PointingHandCursor);
    if (primary) {
        button->setObjectName("primary");
    }
    return button;
}

}

MainWindow::MainWindow() : highscore(HIGHSCORE_FILE) {
    setWindowTitle("Vier gewinnt");
    resize(860, 780);
    setMinimumSize(520, 520);

    highscore.load();   // fehlt die Datei, startet der Highscore einfach leer

    setStyleSheet(
        "QMainWindow, QDialog { background: #f4f6fb; }"
        "QLabel#title { font-size: 40px; font-weight: bold; color: #1d4e89; }"
        "QLabel#subtitle { font-size: 15px; color: #5c677d; }"
        "QLabel#error { color: #c1121f; }"
        "QPushButton { background: #ffffff; border: 1px solid #b8c2d6; border-radius: 8px;"
        "              padding: 6px 18px; font-size: 15px; }"
        "QPushButton:hover { background: #e8eefb; }"
        "QPushButton:disabled { color: #9aa5b8; background: #eef1f7; }"
        "QPushButton#primary { background: #1d4e89; color: white; border: none; }"
        "QPushButton#primary:hover { background: #2a63ab; }"
        "QLineEdit, QComboBox { padding: 6px; border: 1px solid #b8c2d6; border-radius: 6px;"
        "                       background: white; font-size: 15px; }");

    stack = new QStackedWidget;
    setCentralWidget(stack);
    buildMenuPage();
    buildSetupPage();
    buildGamePage();
    stack->setCurrentWidget(menuPage);
}

// ---------------------------------------------------------------- Seiten aufbauen

void MainWindow::buildMenuPage() {
    menuPage = new QWidget;
    auto* layout = new QVBoxLayout(menuPage);
    layout->setContentsMargins(60, 40, 60, 40);
    layout->addStretch(2);

    auto* title = new QLabel("VIER GEWINNT");
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);
    auto* subtitle = new QLabel("Hauptmenü");
    subtitle->setObjectName("subtitle");
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);
    layout->addWidget(subtitle);
    layout->addSpacing(30);

    auto* newGame = makeButton("Neues Spiel", true);
    auto* load = makeButton("Spiel laden");
    auto* scores = makeButton("Highscore anzeigen");
    auto* quit = makeButton("Programm beenden");
    for (QPushButton* b : {newGame, load, scores, quit}) {
        b->setMaximumWidth(360);
        layout->addWidget(b, 0, Qt::AlignHCenter);
        layout->addSpacing(6);
    }
    layout->addStretch(3);

    connect(newGame, &QPushButton::clicked, this, [this] {
        updateSetupPage();
        stack->setCurrentWidget(setupPage);
    });
    connect(load, &QPushButton::clicked, this, [this] { loadSavedGame(); });
    connect(scores, &QPushButton::clicked, this, [this] { showHighscore(); });
    connect(quit, &QPushButton::clicked, this, [this] { close(); });
    stack->addWidget(menuPage);
}

void MainWindow::buildSetupPage() {
    setupPage = new QWidget;
    auto* layout = new QVBoxLayout(setupPage);
    layout->setContentsMargins(60, 40, 60, 40);
    layout->addStretch(1);

    auto* title = new QLabel("Neues Spiel");
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);
    layout->addSpacing(20);

    auto* countRow = new QHBoxLayout;
    countRow->addStretch();
    countRow->addWidget(new QLabel("Anzahl der Spieler:"));
    countBox = new QComboBox;
    countBox->addItems({"2", "3", "4"});
    countRow->addWidget(countBox);
    countRow->addStretch();
    layout->addLayout(countRow);

    sizeLabel = new QLabel;
    sizeLabel->setObjectName("subtitle");
    sizeLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(sizeLabel);
    layout->addSpacing(10);

    for (int i = 0; i < 4; ++i) {
        auto* row = new QHBoxLayout;
        row->addStretch();
        nameLabels[i] = new QLabel(QString("Name von Spieler %1:").arg(i + 1));
        nameLabels[i]->setMinimumWidth(160);
        nameEdits[i] = new QLineEdit;
        nameEdits[i]->setMaxLength(MAX_NAME_LENGTH);
        nameEdits[i]->setMinimumWidth(220);
        row->addWidget(nameLabels[i]);
        row->addWidget(nameEdits[i]);
        row->addStretch();
        layout->addLayout(row);
    }

    setupError = new QLabel;
    setupError->setObjectName("error");
    setupError->setAlignment(Qt::AlignCenter);
    layout->addWidget(setupError);
    layout->addSpacing(10);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch();
    auto* back = makeButton("Zurück");
    auto* start = makeButton("Spiel starten", true);
    buttons->addWidget(back);
    buttons->addWidget(start);
    buttons->addStretch();
    layout->addLayout(buttons);
    layout->addStretch(2);

    connect(countBox, QOverload<int>::of(&QComboBox::currentIndexChanged), this,
            [this](int) { updateSetupPage(); });
    connect(back, &QPushButton::clicked, this, [this] { stack->setCurrentWidget(menuPage); });
    connect(start, &QPushButton::clicked, this, [this] { startFromSetup(); });
    for (QLineEdit* edit : nameEdits) {
        connect(edit, &QLineEdit::returnPressed, this, [this] { startFromSetup(); });
    }
    stack->addWidget(setupPage);
}

void MainWindow::buildGamePage() {
    gamePage = new QWidget;
    auto* layout = new QVBoxLayout(gamePage);
    layout->setContentsMargins(16, 12, 16, 12);

    statusLabel = new QLabel;
    statusLabel->setAlignment(Qt::AlignCenter);
    statusLabel->setStyleSheet("font-size: 18px;");
    layout->addWidget(statusLabel);

    boardWidget = new BoardWidget;
    layout->addWidget(boardWidget, 1);

    auto* buttons = new QHBoxLayout;
    saveButton = makeButton("Spiel speichern");
    auto* menu = makeButton("Zum Hauptmenü");
    buttons->addStretch();
    buttons->addWidget(saveButton);
    buttons->addWidget(menu);
    buttons->addStretch();
    layout->addLayout(buttons);

    connect(boardWidget, &BoardWidget::columnClicked, this, [this](int c) { handleColumn(c); });
    connect(saveButton, &QPushButton::clicked, this, [this] {
        if (game && !game->isFinished() && saveCurrentGame()) {
            statusBar()->showMessage("Spiel wurde in " + qs(SAVE_FILE) + " gespeichert.", 4000);
        }
    });
    connect(menu, &QPushButton::clicked, this, [this] { backToMenu(); });
    stack->addWidget(gamePage);
}

// ---------------------------------------------------------------- Spiel einrichten

void MainWindow::updateSetupPage() {
    int count = countBox->currentText().toInt();
    Board preview(count);
    sizeLabel->setText(QString("Spielfeld: %1 × %2 (Spalten × Reihen)")
                           .arg(preview.getColumns())
                           .arg(preview.getRows()));
    for (int i = 0; i < 4; ++i) {
        bool visible = i < count;
        nameLabels[i]->setVisible(visible);
        nameEdits[i]->setVisible(visible);
        if (visible && nameEdits[i]->text().isEmpty() && i < static_cast<int>(lastNames.size())) {
            nameEdits[i]->setText(qs(lastNames[i]));   // Namen der letzten Runde vorschlagen
        }
    }
    setupError->clear();
}

void MainWindow::startFromSetup() {
    int count = countBox->currentText().toInt();
    std::vector<std::string> names;
    for (int i = 0; i < count; ++i) {
        QString name = nameEdits[i]->text().trimmed();
        if (name.isEmpty()) {
            setupError->setText(QString("Der Name von Spieler %1 darf nicht leer sein.").arg(i + 1));
            nameEdits[i]->setFocus();
            return;
        }
        for (const std::string& other : names) {
            if (qs(other) == name) {
                setupError->setText("Dieser Name ist schon vergeben: " + name);
                nameEdits[i]->setFocus();
                return;
            }
        }
        names.push_back(name.toStdString());
    }
    lastNames = names;
    startGame(names);
}

void MainWindow::startGame(const std::vector<std::string>& names) {
    game = std::make_unique<Game>(names);
    viewOnly = false;
    showGame();
}

void MainWindow::showGame() {
    boardWidget->setGame(game.get());
    boardWidget->setInteractive(!viewOnly);
    saveButton->setEnabled(!viewOnly && !game->isFinished());
    updateStatus();
    stack->setCurrentWidget(gamePage);
}

void MainWindow::updateStatus() {
    if (!game) {
        statusLabel->clear();
        return;
    }
    QString text;
    if (game->getState() == Game::State::Won) {
        text = coloredName(game->getPlayers()[game->getWinner()]) + " hat gewonnen!";
    } else if (game->getState() == Game::State::Draw) {
        text = "Unentschieden: Das Spielfeld ist voll.";
    } else {
        text = coloredName(game->getPlayers()[game->getCurrentPlayer()]) + " ist am Zug";
    }
    if (viewOnly) {
        text += " <span style='color:#5c677d;'>(beendetes Spiel, nur Ansicht)</span>";
    }
    statusLabel->setText(text);
}

// ---------------------------------------------------------------- Spielablauf

void MainWindow::handleColumn(int column) {
    if (!game || game->isFinished()) {
        return;
    }
    Game::MoveResult result = game->play(column);
    if (result == Game::MoveResult::Invalid) {
        statusBar()->showMessage("Diese Spalte ist voll. Bitte eine andere wählen.", 3000);
        return;
    }
    updateStatus();
    boardWidget->repaint();               // Endstand sichtbar machen, bevor der Dialog erscheint
    if (result != Game::MoveResult::Ok) {
        saveButton->setEnabled(false);
        finishGame();
    }
}

// Menue am Spielende: Highscore speichern? Spiel speichern? Neue Runde oder Hauptmenue?
void MainWindow::finishGame() {
    const bool won = game->getState() == Game::State::Won;
    const std::string winnerName = won ? game->getPlayers()[game->getWinner()].getName() : "";

    QDialog dialog(this);
    dialog.setWindowTitle("Spiel beendet");
    auto* layout = new QVBoxLayout(&dialog);
    auto* headline = new QLabel(won ? "<h2>" + qs(winnerName).toHtmlEscaped() + " hat gewonnen!</h2>"
                                    : "<h2>Unentschieden</h2>");
    headline->setAlignment(Qt::AlignCenter);
    layout->addWidget(headline);

    auto* highscoreBox = new QCheckBox("Sieg im Highscore speichern");
    highscoreBox->setChecked(true);
    highscoreBox->setVisible(won);         // bei Unentschieden gibt es keinen Sieger
    auto* saveBox = new QCheckBox("Spiel in " + qs(SAVE_FILE) + " speichern");
    layout->addWidget(highscoreBox);
    layout->addWidget(saveBox);
    layout->addSpacing(10);

    auto* buttons = new QHBoxLayout;
    auto* again = makeButton("Neue Runde", true);
    auto* menu = makeButton("Zum Hauptmenü");
    buttons->addWidget(again);
    buttons->addWidget(menu);
    layout->addLayout(buttons);
    connect(again, &QPushButton::clicked, &dialog, [&dialog] { dialog.done(1); });
    connect(menu, &QPushButton::clicked, &dialog, [&dialog] { dialog.done(2); });

    int choice = dialog.exec();            // 0 (Fenster geschlossen) wird wie "Hauptmenue" behandelt

    if (won && highscoreBox->isChecked()) {
        highscore.addWin(winnerName);
        if (!highscore.save()) {
            QMessageBox::warning(this, "Highscore",
                                 "Der Highscore konnte nicht gespeichert werden (" +
                                     qs(HIGHSCORE_FILE) + ").");
        }
    }
    if (saveBox->isChecked()) {
        saveCurrentGame();
    }

    if (choice == 1) {
        std::vector<std::string> names;
        for (const Player& p : game->getPlayers()) {
            names.push_back(p.getName());
        }
        startGame(names);                  // neue Runde mit denselben Spielern
    } else {
        game.reset();
        boardWidget->setGame(nullptr);
        stack->setCurrentWidget(menuPage);
    }
}

bool MainWindow::saveCurrentGame() {
    std::string error;
    if (!SaveManager::save(SAVE_FILE, *game, error)) {
        QMessageBox::warning(this, "Speichern fehlgeschlagen", qs(error));
        return false;
    }
    return true;
}

// Fragt beim Verlassen eines laufenden Spiels, ob gespeichert werden soll.
bool MainWindow::confirmLeaveRunningGame() {
    if (!game || game->isFinished() || viewOnly) {
        return true;
    }
    QMessageBox::StandardButton answer = QMessageBox::question(
        this, "Spiel läuft noch",
        "Das Spiel ist noch nicht beendet. Möchtest du es speichern, bevor du gehst?",
        QMessageBox::Yes | QMessageBox::No | QMessageBox::Cancel, QMessageBox::Yes);
    if (answer == QMessageBox::Cancel) {
        return false;
    }
    if (answer == QMessageBox::Yes && !saveCurrentGame()) {
        return false;                      // Speichern fehlgeschlagen: lieber im Spiel bleiben
    }
    return true;
}

void MainWindow::backToMenu() {
    if (!confirmLeaveRunningGame()) {
        return;
    }
    game.reset();
    boardWidget->setGame(nullptr);
    stack->setCurrentWidget(menuPage);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (stack->currentWidget() == gamePage && !confirmLeaveRunningGame()) {
        event->ignore();
        return;
    }
    event->accept();
}

// ---------------------------------------------------------------- Highscore und Laden

void MainWindow::showHighscore() {
    QDialog dialog(this);
    dialog.setWindowTitle("Highscore");
    dialog.resize(460, 420);
    auto* layout = new QVBoxLayout(&dialog);

    std::vector<Highscore::Entry> entries = highscore.sorted();
    if (entries.empty()) {
        auto* empty = new QLabel("Noch keine Einträge.");
        empty->setAlignment(Qt::AlignCenter);
        layout->addWidget(empty, 1);
    } else {
        auto* table = new QTableWidget(static_cast<int>(entries.size()), 3);
        table->setHorizontalHeaderLabels({"Rang", "Spieler", "Siege"});
        table->verticalHeader()->setVisible(false);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->setSelectionMode(QAbstractItemView::NoSelection);
        table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
        for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
            table->setItem(i, 0, new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(i, 1, new QTableWidgetItem(qs(entries[i].name)));
            table->setItem(i, 2, new QTableWidgetItem(QString::number(entries[i].wins)));
        }
        layout->addWidget(table, 1);
    }
    if (highscore.getSkippedLines() > 0) {
        auto* note = new QLabel(QString("Hinweis: %1 beschädigte Zeile(n) wurden ignoriert.")
                                    .arg(highscore.getSkippedLines()));
        note->setObjectName("error");
        layout->addWidget(note);
    }
    auto* close = makeButton("Schließen");
    connect(close, &QPushButton::clicked, &dialog, &QDialog::accept);
    layout->addWidget(close);
    dialog.exec();
}

void MainWindow::loadSavedGame() {
    std::vector<SaveData> saves;
    std::string warning, error;
    if (!SaveManager::loadAll(SAVE_FILE, saves, warning, error)) {
        QMessageBox::information(this, "Spiel laden", qs(error));
        return;
    }
    if (!warning.empty()) {
        QMessageBox::warning(this, "Spiel laden", qs(warning));
    }

    QDialog dialog(this);
    dialog.setWindowTitle("Spiel laden");
    dialog.resize(520, 360);
    auto* layout = new QVBoxLayout(&dialog);
    layout->addWidget(new QLabel("Gespeicherte Spiele (neueste zuerst):"));
    auto* list = new QListWidget;
    for (int i = static_cast<int>(saves.size()) - 1; i >= 0; --i) {
        const SaveData& s = saves[i];
        QString status = "läuft noch";
        if (s.state == Game::State::Won) {
            status = "gewonnen von " + qs(s.names[s.winner]);
        } else if (s.state == Game::State::Draw) {
            status = "unentschieden";
        }
        auto* item = new QListWidgetItem(qs(s.title) + "   [" + status + "]");
        item->setData(Qt::UserRole, i);
        list->addItem(item);
    }
    list->setCurrentRow(0);
    layout->addWidget(list, 1);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Ok)->setText("Laden");
    buttons->button(QDialogButtonBox::Cancel)->setText("Abbrechen");
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(list, &QListWidget::itemDoubleClicked, &dialog, [&dialog](QListWidgetItem*) { dialog.accept(); });

    if (dialog.exec() != QDialog::Accepted || !list->currentItem()) {
        return;
    }
    int index = list->currentItem()->data(Qt::UserRole).toInt();
    game = std::make_unique<Game>(saves[index].toGame());
    viewOnly = game->isFinished();         // beendete Spiele nur anschauen
    lastNames = saves[index].names;
    showGame();
}
