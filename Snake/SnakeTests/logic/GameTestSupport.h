#pragma once

#include "IGameObserver.h"
#include "SnakeLogic/src/Game/ClassicMode.h"

#include <gmock/gmock.h>

#include <array>
#include <cstddef>
#include <vector>

namespace SnakeTestSupport
{
class MockGameObserver : public SnakeLogic::IGameObserver
{
public:
    MOCK_METHOD(void, onAppleEaten, (), (override));
    MOCK_METHOD(void, onScoreChanged, (int), (override));
    MOCK_METHOD(void, onGameOver, (int), (override));
    MOCK_METHOD(void, onGameWon, (int), (override));
};

class FixedAppleMode : public SnakeLogic::ClassicMode
{
public:
    explicit FixedAppleMode(SnakeLogic::Position firstApple = {4, 6})
        : positions{firstApple, SnakeLogic::Position{0, 0}}
    {
    }

    SnakeLogic::Position spawnApple(const std::vector<SnakeLogic::Position>&, int, int) override
    {
        return positions.at(nextApple++);
    }

private:
    const std::array<SnakeLogic::Position, 2> positions;
    std::size_t nextApple = 0;
};
}
