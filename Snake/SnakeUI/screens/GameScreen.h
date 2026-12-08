#pragma once

#include "Types.h"

#include <QColor>
#include <QWidget>

class BoardWidget;
class QFrame;
class QLabel;
class SoundPlayer;

// Shows the round and reports what the player presses. It does not know the game: MainWindow passes the
// directions to SnakeLogic and gives back what to draw.
class GameScreen : public QWidget
{
    Q_OBJECT

public:
    explicit GameScreen(SoundPlayer& sound, QWidget* parent = nullptr);

    QSize minimumSizeHint() const override;

    void reset();
    void setScore(int drumsticks);
    void setBoardSize(const QSize& cells); // columns x rows
    void showSnapshot(const SnakeLogic::GameSnapshot& snapshot, int stepMs = 0); // 0 shows it at once
    void setGuideVisible(bool visible);
    void turnHead(SnakeLogic::Direction direction);
    void setGroundColors(const QColor& light, const QColor& dark);
    void setSnakeColor(const QColor& color);
    void playTurnSound(SnakeLogic::Direction direction);

signals:
    void directionRequested(SnakeLogic::Direction direction);
    void pauseRequested();

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private:
    QSize panelSize(int cell) const;
    void layoutPanel();

    SoundPlayer& m_sound;
    QFrame* m_panel;
    BoardWidget* m_board;
    QLabel* m_score;
};
