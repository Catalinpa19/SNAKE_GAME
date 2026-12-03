#include "AchievementService.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace SnakeLogic
{
    namespace
    {
        struct AchievementDefinition
        {
            Achievement id;
            const char* name;
            const char* description;
            ColorKind rewardKind;
            int rewardColor;
            int rewardDrumsticks;
        };

        constexpr std::array<AchievementDefinition, 13> achievementDefinitions{ {
            {Achievement::Eat1, "First Bite", "Eat 1 drumstick", ColorKind::Snake, 4, 0},
            {Achievement::Eat3, "Appetizer", "Eat 3 drumsticks in total", ColorKind::Map, 1, 0},
            {Achievement::Eat5, "Hungry", "Eat 5 drumsticks in total", ColorKind::Snake, 1, 0},
            {Achievement::Eat10, "Full Menu", "Eat 10 drumsticks in total", ColorKind::Map, 5, 0},
            {Achievement::Eat25, "Pollos Family", "Eat 25 drumsticks in total", ColorKind::Snake, 6, 0},
            {Achievement::Eat50, "Head Chef", "Eat 50 drumsticks in total", ColorKind::Map, 3, 0},
            {Achievement::Eat100, "Pollos Empire", "Eat 100 drumsticks in total", ColorKind::Snake, 8, 0},
            {Achievement::Die1, "First Lesson", "Lose a round", ColorKind::Map, 7, 0},
            {Achievement::Die5, "Stubborn", "Die 5 times", ColorKind::Snake, 5, 0},
            {Achievement::Die25, "Never Give Up", "Die 25 times", ColorKind::Map, 8, 0},
            {Achievement::Win1, "Victory!", "Win a round", ColorKind::Snake, -1, 30},
            {Achievement::Win5, "Champion", "Win 5 rounds", ColorKind::Snake, -1, 60},
            {Achievement::Win10, "Legend", "Win 10 rounds", ColorKind::Snake, -1, 100}
        } };

        const AchievementDefinition* findDefinition(Achievement achievement)
        {
            for (const auto& definition : achievementDefinitions)
            {
                if (definition.id == achievement)
                {
                    return &definition;
                }
            }

            return nullptr;
        }
    }

    AchievementService::AchievementService(
        std::shared_ptr<ProfileStore> profileStore
    )
        : profile(std::move(profileStore))
    {
        if (!profile)
        {
            throw std::invalid_argument("Profile store cannot be null");
        }
    }

    std::vector<AchievementInfo> AchievementService::getAchievements() const
    {
        std::vector<AchievementInfo> result;
        result.reserve(achievementDefinitions.size());

        for (const auto& definition : achievementDefinitions)
        {
            result.push_back({
                definition.id,
                definition.name,
                definition.description,
                profile->isAchievementUnlocked(definition.id),
                definition.rewardKind,
                definition.rewardColor,
                definition.rewardDrumsticks
                });
        }

        return result;
    }

    void AchievementService::addObserver(IGameObserver* observer)
    {
        if (observer == nullptr)
        {
            return;
        }

        const auto it = std::find(observers.begin(), observers.end(), observer);

        if (it == observers.end())
        {
            observers.push_back(observer);
        }
    }

    void AchievementService::removeObserver(IGameObserver* observer)
    {
        observers.erase(
            std::remove(observers.begin(), observers.end(), observer),
            observers.end()
        );
    }

    void AchievementService::unlock(Achievement achievement)
    {
        if (findDefinition(achievement) == nullptr)
        {
            return;
        }

        if (!profile->unlockAchievement(achievement))
        {
            return;
        }

        const auto* definition = findDefinition(achievement);
        if (definition->rewardColor >= 0)
        {
            profile->unlockColor(definition->rewardKind, definition->rewardColor);
        }
        if (definition->rewardDrumsticks > 0)
        {
            profile->addApples(definition->rewardDrumsticks);
        }

        for (IGameObserver* observer : observers)
        {
            if (observer != nullptr)
            {
                observer->onAchievementUnlocked(achievement);
            }
        }
    }

    void AchievementService::onAppleEaten()
    {
        const int total = profile->getApplesLifetime();

        if (total >= 1)
        {
            unlock(Achievement::Eat1);
        }

        if (total >= 3)
        {
            unlock(Achievement::Eat3);
        }

        if (total >= 5)
        {
            unlock(Achievement::Eat5);
        }

        if (total >= 10)
        {
            unlock(Achievement::Eat10);
        }

        if (total >= 25)
        {
            unlock(Achievement::Eat25);
        }

        if (total >= 50)
        {
            unlock(Achievement::Eat50);
        }

        if (total >= 100)
        {
            unlock(Achievement::Eat100);
        }
    }

    void AchievementService::onScoreChanged(int newScore)
    {
        static_cast<void>(newScore);
    }

    void AchievementService::onGameOver(int finalScore)
    {
        static_cast<void>(finalScore);
        const int total = profile->getDeaths();
        if (total >= 1) unlock(Achievement::Die1);
        if (total >= 5) unlock(Achievement::Die5);
        if (total >= 25) unlock(Achievement::Die25);
    }

    void AchievementService::onGameWon(int finalScore)
    {
        static_cast<void>(finalScore);
        const int total = profile->getWins();
        if (total >= 1) unlock(Achievement::Win1);
        if (total >= 5) unlock(Achievement::Win5);
        if (total >= 10) unlock(Achievement::Win10);
    }
}