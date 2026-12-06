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

TEST(GameLogicTests, NegativeAppleCountSpawnsNoApples)
{
    const auto game = Factory::createGame({.appleCount = -1}, {});
    EXPECT_TRUE(game->getApples().empty());
}

TEST(GameLogicTests, PauseBeforeStartKeepsGameReady)
{
    const auto game = Factory::createGame({.appleCount = 0}, {});
    game->pause();
    EXPECT_EQ(game->getState(), GameState::Ready);
}

TEST(GameLogicTests, ResumeBeforeStartKeepsGameReady)
{
    const auto game = Factory::createGame({.appleCount = 0}, {});
    game->resume();
    EXPECT_EQ(game->getState(), GameState::Ready);
}

TEST(GameLogicTests, StartDoesNotResumeAPausedGame)
{
    const auto game = Factory::createGame({.appleCount = 0}, {});
    game->start();
    game->pause();
    game->start();
    EXPECT_EQ(game->getState(), GameState::Paused);
}

TEST(GameLogicTests, KeepsQueuedTurnDuringPause)
{
    const auto game = Factory::createGame({.board = BoardSize::Small, .appleCount = 0}, {});
    game->start();
    ASSERT_TRUE(game->changeDirection(Direction::Up));
    game->pause();
    game->tick();
    game->resume();
    game->tick();
    EXPECT_EQ(game->getSnakeBody().front(), (Position{3, 5}));
}

TEST(GameLogicTests, SpawnsTheRequestedNumberOfApples)
{
    const auto game = Factory::createGame({.appleCount = 3}, {});
    EXPECT_EQ(game->getApples().size(), 3u);
}

TEST(GameLogicTests, RejectsAnAppleOutsideTheBoard)
{
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>(Position{-1, 0}));
    EXPECT_TRUE(game.getApples().empty());
}

TEST(GameLogicTests, RejectsAnAppleOnTheSnake)
{
    Game game({.board = BoardSize::Small}, {}, std::make_unique<FixedAppleMode>(Position{4, 5}));
    EXPECT_TRUE(game.getApples().empty());
}
}
