#include "SnakeLogic/src/Game/ClassicMode.h"

#include <gtest/gtest.h>

#include <vector>

namespace
{
using namespace SnakeLogic;

TEST(ClassicModeLogicTests, CanMoveIntoTheVacatingTail)
{
    const ClassicMode mode;
    const std::vector<Position> body{{2, 2}, {2, 1}, {1, 1}, {1, 2}};

    EXPECT_TRUE(mode.isCollision({2, 1}, body, 5, 4));
    EXPECT_FALSE(mode.isCollision({1, 2}, body, 5, 4));
    EXPECT_FALSE(mode.isCollision({2, 3}, body, 5, 4));
}

TEST(ClassicModeLogicTests, ApplesSpawnOnlyInFreeCells)
{
    ClassicMode mode;
    std::vector<Position> occupied{{0, 0}, {0, 1}, {1, 0}};
    EXPECT_EQ(mode.spawnApple(occupied, 2, 2), (Position{1, 1}));

    occupied.push_back({1, 1});
    EXPECT_EQ(mode.spawnApple(occupied, 2, 2), (Position{-1, -1}));
}

TEST(ClassicModeLogicTests, DetectsTopWall)
{
    EXPECT_TRUE(ClassicMode().isCollision({-1, 2}, {}, 5, 4));
}

TEST(ClassicModeLogicTests, DetectsBottomWall)
{
    EXPECT_TRUE(ClassicMode().isCollision({4, 2}, {}, 5, 4));
}

TEST(ClassicModeLogicTests, DetectsLeftWall)
{
    EXPECT_TRUE(ClassicMode().isCollision({2, -1}, {}, 5, 4));
}

TEST(ClassicModeLogicTests, DetectsRightWall)
{
    EXPECT_TRUE(ClassicMode().isCollision({2, 5}, {}, 5, 4));
}

TEST(ClassicModeLogicTests, AllowsAnEmptyBoardCorner)
{
    EXPECT_FALSE(ClassicMode().isCollision({3, 4}, {}, 5, 4));
}

TEST(ClassicModeLogicTests, AppleSpawnsOnASingleCellBoard)
{
    EXPECT_EQ(ClassicMode().spawnApple({}, 1, 1), (Position{0, 0}));
}
}
