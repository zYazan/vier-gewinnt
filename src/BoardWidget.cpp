#include "BoardWidget.h"

#include <QMouseEvent>
#include <QPainter>
#include <algorithm>

namespace {

QPoint eventPosition(const QMouseEvent* event) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    return event->position().toPoint();
#else
    return event->pos();
#endif
}

}

BoardWidget::BoardWidget(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);   // Hover-Vorschau auch ohne gedrueckte Maustaste
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void BoardWidget::setGame(const Game* newGame) {
    game = newGame;
    hoverColumn = -1;
    update();
}

void BoardWidget::setInteractive(bool value) {
    interactive = value;
    hoverColumn = -1;
    update();
}

QColor BoardWidget::colorFor(char symbol) {
    switch (symbol) {
        case 'X': return QColor("#e63946");   // rot
        case 'O': return QColor("#ffd23f");   // gelb
        case '#': return QColor("#2ec4b6");   // tuerkis
        case '@': return QColor("#c77dff");   // violett
        default:  return QColor("#0b132b");   // leeres Loch
    }
}

QSize BoardWidget::sizeHint() const { return QSize(720, 640); }

QSize BoardWidget::minimumSizeHint() const { return QSize(360, 320); }

// Berechnet Zellgroesse und Ursprung so, dass das Feld (plus eine Zeile fuer die Vorschau
// oben) immer komplett und mittig im Widget liegt - egal ob 7x6 oder 11x10.
bool BoardWidget::computeLayout(double& cell, double& originX, double& originY) const {
    if (!game) {
        return false;
    }
    const int columns = game->getBoard().getColumns();
    const int rows = game->getBoard().getRows();
    cell = std::min(width() / static_cast<double>(columns),
                    height() / static_cast<double>(rows + 1));
    originX = (width() - cell * columns) / 2.0;
    originY = (height() - cell * (rows + 1)) / 2.0;
    return cell > 0;
}

int BoardWidget::columnAt(const QPoint& position) const {
    double cell, ox, oy;
    if (!computeLayout(cell, ox, oy)) {
        return -1;
    }
    double x = position.x() - ox;
    if (x < 0 || x >= cell * game->getBoard().getColumns()) {
        return -1;
    }
    return static_cast<int>(x / cell);
}

void BoardWidget::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    double cell, ox, oy;
    if (!computeLayout(cell, ox, oy)) {
        return;
    }
    const Board& board = game->getBoard();
    const int rows = board.getRows();
    const int columns = board.getColumns();
    const double radius = cell * 0.4;

    // Vorschau: Stein des aktuellen Spielers ueber der Spalte unter der Maus
    const bool canPlay = interactive && !game->isFinished();
    if (canPlay && hoverColumn >= 0) {
        char symbol = game->getPlayers()[game->getCurrentPlayer()].getSymbol();
        painter.setPen(Qt::NoPen);
        painter.setBrush(colorFor(symbol));
        painter.drawEllipse(QPointF(ox + cell * (hoverColumn + 0.5), oy + cell * 0.5), radius, radius);
    }

    // Blaue Spielfeldtafel
    QRectF boardRect(ox, oy + cell, cell * columns, cell * rows);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#1d4e89"));
    painter.drawRoundedRect(boardRect, cell * 0.2, cell * 0.2);

    // Aktuelle Spalte leicht aufhellen
    if (canPlay && hoverColumn >= 0) {
        painter.setBrush(QColor(255, 255, 255, 35));
        painter.drawRect(QRectF(ox + cell * hoverColumn, oy + cell, cell, cell * rows));
    }

    // Loecher bzw. Spielsteine
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            painter.setBrush(colorFor(board.getCell(r, c)));
            painter.drawEllipse(QPointF(ox + cell * (c + 0.5), oy + cell * (r + 1.5)), radius, radius);
        }
    }

    // Gewinnreihe mit weissem Ring hervorheben
    painter.setBrush(Qt::NoBrush);
    painter.setPen(QPen(Qt::white, std::max(2.0, cell * 0.08)));
    for (const auto& pos : game->getWinLine()) {
        painter.drawEllipse(QPointF(ox + cell * (pos.second + 0.5), oy + cell * (pos.first + 1.5)),
                            radius, radius);
    }
}

void BoardWidget::mouseMoveEvent(QMouseEvent* event) {
    int column = columnAt(eventPosition(event));
    if (column != hoverColumn) {
        hoverColumn = column;
        update();
    }
}

void BoardWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() != Qt::LeftButton || !interactive || !game || game->isFinished()) {
        return;
    }
    int column = columnAt(eventPosition(event));
    if (column >= 0) {
        emit columnClicked(column);
    }
}

void BoardWidget::leaveEvent(QEvent*) {
    hoverColumn = -1;
    update();
}
