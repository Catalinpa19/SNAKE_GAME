#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Enums.h"

namespace SnakeLogic
{
    class IProgressService;
    class ISkinService;
    class IAchievementService;

    struct Position
    {
        int row = 0;
        int column = 0;

        bool operator==(const Position&) const = default;
    };

    struct GameSettings
    {
        GameModeId mode = GameModeId::Classic;
        BoardSize board = BoardSize::Medium;
        GameSpeed speed = GameSpeed::Normal;
        int appleCount = 1;
    };

    struct SkinInfo
    {
        ColorKind kind = ColorKind::Snake;
        int color = 0;
        std::string name;
        ColorSource source = ColorSource::Default;
        int price = 0;
        bool unlocked = false;
        bool equipped = false;
    };

    struct AchievementInfo
    {
        Achievement id;
        std::string name;
        std::string description;
        bool unlocked = false;

        ColorKind rewardKind = ColorKind::Snake;
        int rewardColor = -1;
        int rewardDrumsticks = 0;
    };

    struct GameSnapshot
    {
        GameState state = GameState::Ready;
        std::vector<Position> snakeBody;
        std::vector<Position> apples;
        int score = 0;
    };

    struct Services
    {
        std::shared_ptr<IProgressService> progress;
        std::shared_ptr<ISkinService> skins;
        std::shared_ptr<IAchievementService> achievements;
    };
}