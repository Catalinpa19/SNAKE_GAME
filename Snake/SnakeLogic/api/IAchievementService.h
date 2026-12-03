#pragma once

#include "Types.h"
#include "IGameObserver.h"

#include <vector>

namespace SnakeLogic
{
    class IAchievementService : public IGameObserver
    {
    public:
        virtual ~IAchievementService() = default;

        virtual std::vector<AchievementInfo> getAchievements() const = 0;

        virtual void addObserver(IGameObserver* observer) = 0;
        virtual void removeObserver(IGameObserver* observer) = 0;
    };
}