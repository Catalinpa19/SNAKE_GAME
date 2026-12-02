#pragma once

#include "IAchievementService.h"
#include "ProfileStore.h"

#include <memory>
#include <vector>

namespace SnakeLogic
{
    class AchievementService final : public IAchievementService
    {
    private:
        std::shared_ptr<ProfileStore> profile;
        std::vector<IGameObserver*> observers;

        void unlock(Achievement achievement);

    public:
        explicit AchievementService(
            std::shared_ptr<ProfileStore> profileStore
        );

        std::vector<AchievementInfo> getAchievements() const override;

        void addObserver(IGameObserver* observer) override;
        void removeObserver(IGameObserver* observer) override;

        void onAppleEaten() override;
        void onScoreChanged(int newScore) override;
        void onGameOver(int finalScore) override;
        void onGameWon(int finalScore) override;
    };
}