#include "Factory.h"
#include "IGameObserver.h"
#include "SnakeLogic/src/Game/Board.h"
#include "SnakeLogic/src/Game/ClassicMode.h"
#include "SnakeLogic/src/Game/Game.h"
#include "SnakeLogic/src/Game/Snake.h"

#include <gmock/gmock.h>

#include <array>
#include <memory>
#include <stdexcept>
#include <vector>

namespace
{
using namespace SnakeLogic;
using ::testing::ElementsAre;
using ::testing::StrictMock;

class MockGameObserver : public IGameObserver
{
public:
    MOCK_METHOD(void, onAppleEaten, (), (override));
    MOCK_METHOD(void, onScoreChanged, (int), (override));
    MOCK_METHOD(void, onGameOver, (int), (override));
    MOCK_METHOD(void, onGameWon, (int), (override));
};

class FixedAppleMode : public ClassicMode
{
public:
    Position spawnApple(const std::vector<Position>&, int, int) override
    {
        return positions.at(nextApple++);
    }

private:
    const std::array<Position, 2> positions{{{4, 6}, {0, 0}}};
    std::size_t nextApple = 0;
};

TEST(GameLogicTests, BoardPresetsCenterTheSnake)
{
    struct Preset
    {
        BoardSize size;
        int width;
        int height;
    };

    for (const auto& preset : {Preset{BoardSize::Small, 10, 9},
                               Preset{BoardSize::Medium, 17, 15},
                               Preset{BoardSize::Large, 24, 21}})
    {
        SCOPED_TRACE(static_cast<int>(preset.size));
        const auto game = Factory::createGame({.board = preset.size, .appleCount = 0}, {});
        EXPECT_EQ(game->getBoardWidth(), preset.width);
        EXPECT_EQ(game->getBoardHeight(), preset.height);
        EXPECT_EQ(game->getState(), GameState::Ready);
        EXPECT_EQ(game->getScore(), 0);
        EXPECT_TRUE(game->getApples().empty());

        const int row = preset.height / 2;
        const int column = preset.width / 2;
        EXPECT_THAT(game->getSnakeBody(),
                    ElementsAre(Position{row, column}, Position{row, column - 1},
                                Position{row, column - 2}));
    }
}

TEST(GameLogicTests, SnakeOnlyMovesWhileRunning)
{
    const auto game = Factory::createGame({.board = BoardSize::Small, .appleCount = 0}, {});
    const auto initialBody = game->getSnakeBody();

    game->tick();
    EXPECT_EQ(game->getSnakeBody(), initialBody);

    game->start();
    ASSERT_EQ(game->getState(), GameState::Running);
    game->tick();
    const auto movedBody = game->getSnakeBody();
    EXPECT_THAT(movedBody, ElementsAre(Position{4, 6}, Position{4, 5}, Position{4, 4}));

    game->pause();
    EXPECT_EQ(game->getState(), GameState::Paused);
    game->tick();
    EXPECT_EQ(game->getSnakeBody(), movedBody);

    game->resume();
    EXPECT_EQ(game->getState(), GameState::Running);
    game->tick();
    EXPECT_THAT(game->getSnakeBody(),
                ElementsAre(Position{4, 7}, Position{4, 6}, Position{4, 5}));
}

TEST(GameLogicTests, AppliesOneQueuedTurnPerTick)
{
    const auto game = Factory::createGame({.board = BoardSize::Small, .appleCount = 0}, {});
    game->start();

    EXPECT_FALSE(game->changeDirection(Direction::Right));
    EXPECT_FALSE(game->changeDirection(Direction::Left));
    ASSERT_TRUE(game->changeDirection(Direction::Up));
    EXPECT_FALSE(game->changeDirection(Direction::Down));
    ASSERT_TRUE(game->changeDirection(Direction::Left));
    EXPECT_FALSE(game->changeDirection(Direction::Up));

    game->tick();
    EXPECT_EQ(game->getSnakeBody().front(), (Position{3, 5}));
    game->tick();
    EXPECT_EQ(game->getSnakeBody().front(), (Position{3, 4}));
    game->tick();
    EXPECT_EQ(game->getSnakeBody().front(), (Position{3, 3}));
}

TEST(GameLogicTests, EatingAnAppleGrowsTheSnakeAndScores)
{
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>());
    ASSERT_THAT(game.getApples(), ElementsAre(Position{4, 6}));

    game.start();
    game.tick();

    EXPECT_EQ(game.getScore(), 1);
    EXPECT_THAT(game.getSnakeBody(),
                ElementsAre(Position{4, 6}, Position{4, 5}, Position{4, 4}, Position{4, 3}));
    EXPECT_THAT(game.getApples(), ElementsAre(Position{0, 0}));
    EXPECT_EQ(game.getState(), GameState::Running);
}

TEST(GameLogicTests, HittingAWallEndsTheGame)
{
    StrictMock<MockGameObserver> observer;
    const auto game = Factory::createGame({.board = BoardSize::Small, .appleCount = 0}, {});
    game->addObserver(&observer);
    game->start();

    for (int step = 0; step < 4; ++step)
    {
        game->tick();
        ASSERT_EQ(game->getState(), GameState::Running);
    }
    const auto bodyAtWall = game->getSnakeBody();
    ASSERT_EQ(bodyAtWall.front(), (Position{4, 9}));

    EXPECT_CALL(observer, onGameOver(0));
    game->tick();
    EXPECT_EQ(game->getState(), GameState::GameOver);
    game->tick();
    EXPECT_EQ(game->getSnakeBody(), bodyAtWall);
    EXPECT_FALSE(game->changeDirection(Direction::Up));
}

TEST(GameLogicTests, AbandonedGameCannotRestart)
{
    StrictMock<MockGameObserver> observer;
    const auto game = Factory::createGame({.appleCount = 0}, {});
    game->addObserver(&observer);
    game->start();
    const auto body = game->getSnakeBody();

    game->abandon();
    game->start();
    game->resume();
    game->tick();

    EXPECT_EQ(game->getState(), GameState::GameOver);
    EXPECT_EQ(game->getSnakeBody(), body);
}

TEST(GameLogicTests, HittingTheBodyEndsTheGame)
{
    StrictMock<MockGameObserver> observer;
    // Fill every free cell so the snake grows on each move into an unoccupied cell.
    const auto game = Factory::createGame({.board = BoardSize::Small, .appleCount = 90}, {});
    EXPECT_EQ(game->getApples().size(), 87u);
    game->start();
    game->tick();
    ASSERT_TRUE(game->changeDirection(Direction::Up));
    game->tick();
    ASSERT_TRUE(game->changeDirection(Direction::Left));
    game->tick();
    ASSERT_EQ(game->getState(), GameState::Running);
    ASSERT_EQ(game->getScore(), 3);
    const auto body = game->getSnakeBody();

    game->addObserver(&observer);
    EXPECT_CALL(observer, onGameOver(3));
    ASSERT_TRUE(game->changeDirection(Direction::Down));
    game->tick();

    EXPECT_EQ(game->getState(), GameState::GameOver);
    EXPECT_EQ(game->getSnakeBody(), body);
    EXPECT_EQ(game->getScore(), 3);
}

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

TEST(GameLogicTests, NegativeAppleCountSpawnsNoApples)
{
    const auto game = Factory::createGame({.appleCount = -1}, {});
    EXPECT_TRUE(game->getApples().empty());
}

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

TEST(GameObserverTests, ReportsAppleBeforeNewScore)
{
    StrictMock<MockGameObserver> observer;
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>());
    game.addObserver(&observer);

    ::testing::InSequence events;
    EXPECT_CALL(observer, onAppleEaten());
    EXPECT_CALL(observer, onScoreChanged(1));
    game.start();
    game.tick();
}

TEST(GameObserverTests, RegisteringTwiceStillNotifiesOnce)
{
    StrictMock<MockGameObserver> observer;
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>());
    game.addObserver(&observer);
    game.addObserver(&observer);

    EXPECT_CALL(observer, onAppleEaten());
    EXPECT_CALL(observer, onScoreChanged(1));
    game.start();
    game.tick();
}

TEST(GameObserverTests, NotifiesAllRegisteredObservers)
{
    StrictMock<MockGameObserver> first;
    StrictMock<MockGameObserver> second;
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>());
    game.addObserver(&first);
    game.addObserver(&second);

    EXPECT_CALL(first, onAppleEaten());
    EXPECT_CALL(first, onScoreChanged(1));
    EXPECT_CALL(second, onAppleEaten());
    EXPECT_CALL(second, onScoreChanged(1));
    game.start();
    game.tick();
}

TEST(GameObserverTests, RemovedObserverStopsReceivingNotifications)
{
    StrictMock<MockGameObserver> removed;
    StrictMock<MockGameObserver> remaining;
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>());
    game.addObserver(&removed);
    game.addObserver(&remaining);
    game.removeObserver(&removed);

    EXPECT_CALL(remaining, onAppleEaten());
    EXPECT_CALL(remaining, onScoreChanged(1));
    game.start();
    game.tick();
}

TEST(GameObserverTests, IgnoresNullObservers)
{
    StrictMock<MockGameObserver> observer;
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>());
    game.addObserver(nullptr);
    game.addObserver(&observer);
    game.removeObserver(nullptr);

    EXPECT_CALL(observer, onAppleEaten());
    EXPECT_CALL(observer, onScoreChanged(1));
    game.start();
    game.tick();
}

TEST(GameObserverTests, ReportsOneWinWhenTheSnakeFillsTheBoard)
{
    StrictMock<MockGameObserver> observer;
    const auto game = Factory::createGame({.board = BoardSize::Small, .appleCount = 90}, {});
    game->start();

    auto direction = Direction::Right;
    const auto move = [&](Direction nextDirection, int steps)
    {
        if (nextDirection != direction)
        {
            EXPECT_TRUE(game->changeDirection(nextDirection));
            direction = nextDirection;
        }
        for (int step = 0; step < steps; ++step)
        {
            game->tick();
        }
    };

    // Cover the right half of the starting row, then sweep rows 5 and 6.
    move(Direction::Right, 4);
    move(Direction::Down, 1);
    move(Direction::Left, 8);
    move(Direction::Down, 1);
    move(Direction::Right, 8);

    // Weave through the bottom two rows, leaving column 0 for the return.
    move(Direction::Down, 2);
    for (int column = 8; column >= 1; --column)
    {
        move(Direction::Left, 1);
        move(column % 2 == 0 ? Direction::Up : Direction::Down, 1);
    }
    move(Direction::Left, 1);
    move(Direction::Up, 8);

    // Sweep the top four rows and return to the last free cell in the starting row.
    move(Direction::Right, 9);
    move(Direction::Down, 1);
    move(Direction::Left, 8);
    move(Direction::Down, 1);
    move(Direction::Right, 8);
    move(Direction::Down, 1);
    move(Direction::Left, 8);
    move(Direction::Down, 1);
    ASSERT_EQ(game->getState(), GameState::Running);
    ASSERT_EQ(game->getScore(), 86);
    ASSERT_THAT(game->getApples(), ElementsAre(Position{4, 2}));

    game->addObserver(&observer);
    ::testing::InSequence events;
    EXPECT_CALL(observer, onAppleEaten());
    EXPECT_CALL(observer, onScoreChanged(87));
    EXPECT_CALL(observer, onGameWon(87));
    move(Direction::Right, 1);
    EXPECT_EQ(game->getState(), GameState::GameOver);
    EXPECT_EQ(game->getSnakeBody().size(), 90u);
    EXPECT_TRUE(game->getApples().empty());
    game->tick();
}
}
