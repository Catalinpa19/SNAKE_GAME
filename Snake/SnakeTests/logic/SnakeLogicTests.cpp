#include "SnakeLogic/src/Game/Snake.h"

#include <gmock/gmock.h>

#include <stdexcept>

namespace
{
using namespace SnakeLogic;
using ::testing::ElementsAre;

TEST(SnakeLogicTests, RejectsAnEmptyBody)
{
    EXPECT_THROW(Snake({}, Direction::Right), std::invalid_argument);
}

TEST(SnakeLogicTests, SnakeWithOneSegmentCanReverse)
{
    Snake snake({{2, 2}}, Direction::Right);
    ASSERT_TRUE(snake.changeDirection(Direction::Left));
    snake.move();
    EXPECT_THAT(snake.getBody(), ElementsAre(Position{2, 1}));
}

TEST(SnakeLogicTests, SnakeWithTwoSegmentsCannotReverse)
{
    Snake snake({{2, 2}, {2, 1}}, Direction::Right);
    EXPECT_FALSE(snake.changeDirection(Direction::Left));
    snake.move();
    EXPECT_THAT(snake.getBody(), ElementsAre(Position{2, 3}, Position{2, 2}));
}

TEST(SnakeLogicTests, HeadIsFirstBodySegment)
{
    const Snake snake({{2, 2}, {2, 1}}, Direction::Right);
    EXPECT_EQ(snake.getHead(), (Position{2, 2}));
}

TEST(SnakeLogicTests, StartsInGivenDirection)
{
    const Snake snake({{2, 2}}, Direction::Down);
    EXPECT_EQ(snake.getDirection(), Direction::Down);
}

TEST(SnakeLogicTests, RejectsRepeatedDirection)
{
    Snake snake({{2, 2}}, Direction::Up);
    EXPECT_FALSE(snake.changeDirection(Direction::Up));
}

TEST(SnakeLogicTests, CanTurnAtRightAngles)
{
    Snake snake({{2, 2}, {2, 1}}, Direction::Right);
    ASSERT_TRUE(snake.changeDirection(Direction::Up));
    EXPECT_EQ(snake.getDirection(), Direction::Up);
}

TEST(SnakeLogicTests, MovingUpDecreasesRow)
{
    Snake snake({{2, 2}}, Direction::Up);
    snake.move();
    EXPECT_EQ(snake.getHead(), (Position{1, 2}));
}

TEST(SnakeLogicTests, MovingDownIncreasesRow)
{
    Snake snake({{2, 2}}, Direction::Down);
    snake.move();
    EXPECT_EQ(snake.getHead(), (Position{3, 2}));
}

TEST(SnakeLogicTests, GrowingKeepsTheOldTail)
{
    Snake snake({{2, 2}, {2, 1}}, Direction::Right);
    snake.move(true);
    EXPECT_THAT(snake.getBody(), ElementsAre(Position{2, 3}, Position{2, 2}, Position{2, 1}));
}
}
