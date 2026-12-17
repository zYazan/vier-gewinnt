#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <QColor>
#include <QWidget>

#include "Game.h"

// Zeichnet das Spielfeld und meldet, in welche Spalte geklickt wurde.
// Das Widget kennt nur das Game-Objekt (nur lesend) - die Regeln bleiben in der Klasse Game.
class BoardWidget : public QWidget {
    Q_OBJECT

private:
    const Game* game = nullptr;
    int hoverColumn = -1;
    bool interactive = true;

    bool computeLayout(double& cell, double& originX, double& originY) const;
    int columnAt(const QPoint& position) const;

public:
    explicit BoardWidget(QWidget* parent = nullptr);

    void setGame(const Game* newGame);
    void setInteractive(bool value);

    // Feste Farbe pro Spielersymbol (auch fuer die Statuszeile).
    static QColor colorFor(char symbol);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void columnClicked(int column);   // 0-basiert

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
};

#endif
