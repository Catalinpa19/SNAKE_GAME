
#pragma once

#include "Enums.h"

#include <string>
#include <unordered_map>
#include <vector>

namespace SnakeLogic
{
    class ProfileStore
    {
    private:
        std::string filePath;

        int applesBalance = 0;
        int applesLifetime = 0;
        int gamesPlayed = 0;
        int deaths = 0;
        int wins = 0;

        int equippedSnakeColor = static_cast<int>(SnakeColor::Blue);
        int equippedMapColor = static_cast<int>(MapColor::Sand);

        std::vector<int> unlockedSnakeColors{
            static_cast<int>(SnakeColor::Blue)
        };

        std::vector<int> unlockedMapColors{
            static_cast<int>(MapColor::Sand)
        };

        std::vector<Achievement> unlockedAchievements;
        std::unordered_map<int, int> highScores;

        void load();
        void save() const;

        static int getHighScoreKey(GameModeId mode, BoardSize board);
        static bool isValidColor(ColorKind kind, int color);
        static bool isValidAchievement(int value);

    public:
        explicit ProfileStore(const std::string& filePath);

        int getApplesBalance() const;
        int getApplesLifetime() const;
        int getGamesPlayed() const;
        int getDeaths() const;
        int getWins() const;

        int getHighScore(GameModeId mode, BoardSize board) const;

        void addApple();
        void addApples(int amount);
        void addBonusApples(int amount);
        bool trySpendApples(int amount);

        void incrementGamesPlayed();
        void incrementDeaths();
        void incrementWins();

        void updateHighScore(
            GameModeId mode,
            BoardSize board,
            int score
        );

        std::vector<int> getUnlockedColors(ColorKind kind) const;
        int getEquippedColor(ColorKind kind) const;
        bool isColorUnlocked(ColorKind kind, int color) const;
        bool unlockColor(ColorKind kind, int color);
        bool equipColor(ColorKind kind, int color);

        std::vector<Achievement> getUnlockedAchievements() const;
        bool isAchievementUnlocked(Achievement achievement) const;
        bool unlockAchievement(Achievement achievement);
    };
}
