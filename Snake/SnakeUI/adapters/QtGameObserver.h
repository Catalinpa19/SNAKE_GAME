#pragma once

#include "IGameObserver.h"

#include <QObject>

// The UI observer of SnakeLogic: it is registered on a game round and on the achievement service, and
// turns their notifications into Qt signals.
class QtGameObserver : public QObject, public SnakeLogic::IGameObserver
{
    Q_OBJECT

public:
    using QObject::QObject;

    void onAppleEaten() override { emit appleEaten(); }
    void onScoreChanged(int newScore) override { emit scoreChanged(newScore); }
    void onGameOver(int finalScore) override { emit gameOver(finalScore); }
    void onGameWon(int finalScore) override { emit gameWon(finalScore); }
    void onAchievementUnlocked(SnakeLogic::Achievement achievement) override { emit achievementUnlocked(achievement); }

signals:
    void appleEaten();
    void scoreChanged(int score);
    void gameOver(int finalScore);
    void gameWon(int finalScore);
    void achievementUnlocked(SnakeLogic::Achievement achievement);
};
