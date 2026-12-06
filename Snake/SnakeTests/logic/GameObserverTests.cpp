#include "Factory.h"
#include "GameTestSupport.h"
#include "SnakeLogic/src/Game/Game.h"

#include <gmock/gmock.h>

#include <memory>

namespace
{
using namespace SnakeLogic;
using ::testing::ElementsAre;
using ::testing::StrictMock;
using SnakeTestSupport::FixedAppleMode;
using SnakeTestSupport::MockGameObserver;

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

TEST(GameObserverTests, MovingWithoutEatingSendsNoNotification)
{
    StrictMock<MockGameObserver> observer;
    const auto game = Factory::createGame({.appleCount = 0}, {});
    game->addObserver(&observer);
    game->start();
    game->tick();
}

TEST(GameObserverTests, PausingAndResumingSendNoNotification)
{
    StrictMock<MockGameObserver> observer;
    const auto game = Factory::createGame({.appleCount = 0}, {});
    game->addObserver(&observer);
    game->start();
    game->pause();
    game->resume();
}

TEST(GameObserverTests, CanRegisterAgainAfterRemoval)
{
    StrictMock<MockGameObserver> observer;
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>());
    game.addObserver(&observer);
    game.removeObserver(&observer);
    game.addObserver(&observer);
    EXPECT_CALL(observer, onAppleEaten());
    EXPECT_CALL(observer, onScoreChanged(1));
    game.start();
    game.tick();
}
}
