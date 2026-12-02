#pragma once

#include "Enums.h"

namespace SnakeLogic
{
    class IGameObserver
    {
    public:
        virtual ~IGameObserver() = default;

        virtual void onAppleEaten() {}
        virtual void onScoreChanged(int newScore) {}
        virtual void onGameOver(int finalScore) {}
        virtual void onGameWon(int finalScore) {}
        virtual void onAchievementUnlocked(Achievement achievement) {}
    };
}