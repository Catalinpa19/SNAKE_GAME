#include "SnakeLogic/src/Game/Board.h"

#include <gtest/gtest.h>

namespace
{
using namespace SnakeLogic;

TEST(BoardLogicTests, AcceptsCornersAndRejectsPositionsOutside)
{
    const Board board(5, 3);
    EXPECT_TRUE(board.isInside(0, 0));
    EXPECT_TRUE(board.isInside(2, 4));
    EXPECT_FALSE(board.isInside(-1, 0));
    EXPECT_FALSE(board.isInside(0, -1));
    EXPECT_FALSE(board.isInside(3, 0));
    EXPECT_FALSE(board.isInside(0, 5));
}

TEST(BoardLogicTests, WidthMatchesConstructor)
{
    EXPECT_EQ(Board(5, 3).getWidth(), 5);
}

TEST(BoardLogicTests, HeightMatchesConstructor)
{
    EXPECT_EQ(Board(5, 3).getHeight(), 3);
}

TEST(BoardLogicTests, OneCellBoardContainsOrigin)
{
    EXPECT_TRUE(Board(1, 1).isInside(0, 0));
}

TEST(BoardLogicTests, ZeroWidthBoardHasNoCells)
{
    EXPECT_FALSE(Board(0, 3).isInside(0, 0));
}

TEST(BoardLogicTests, ZeroHeightBoardHasNoCells)
{
    EXPECT_FALSE(Board(5, 0).isInside(0, 0));
}
}
