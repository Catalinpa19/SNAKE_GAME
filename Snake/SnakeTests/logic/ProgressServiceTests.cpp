#include "ProfileTestSupport.h"
#include "SnakeLogic/src/Game/ProgressService.h"

#include <gmock/gmock.h>

#include <memory>
#include <stdexcept>

namespace
{
using namespace SnakeLogic;
using SnakeTestSupport::TempProfile;

class ProgressServiceTests : public ::testing::Test
{
protected:
    TempProfile file;
    std::shared_ptr<ProfileStore> profile = std::make_shared<ProfileStore>(file.path());
    ProgressService progress{profile};
};

TEST(ProgressServiceCreationTests, RejectsAMissingProfile)
{
    EXPECT_THROW(ProgressService(nullptr), std::invalid_argument);
}

TEST_F(ProgressServiceTests, StartsFromAnEmptyProfile)
{
    EXPECT_EQ(progress.getApplesBalance(), 0);
    EXPECT_EQ(progress.getApplesLifetime(), 0);
    EXPECT_EQ(progress.getGamesPlayed(), 0);
    EXPECT_EQ(progress.getDeaths(), 0);
    EXPECT_EQ(progress.getWins(), 0);
    EXPECT_EQ(progress.getHighScore(GameModeId::Classic, BoardSize::Medium), 0);
}

TEST_F(ProgressServiceTests, AnEatenAppleGoesInTheWalletAndInTheTotal)
{
    progress.onAppleEaten();
    progress.onAppleEaten();

    EXPECT_EQ(progress.getApplesBalance(), 2);
    EXPECT_EQ(progress.getApplesLifetime(), 2);
}

TEST_F(ProgressServiceTests, ALostRoundCountsAsAGameAndADeath)
{
    progress.onGameOver(7);

    EXPECT_EQ(progress.getGamesPlayed(), 1);
    EXPECT_EQ(progress.getDeaths(), 1);
    EXPECT_EQ(progress.getWins(), 0);
}

TEST_F(ProgressServiceTests, AWonRoundCountsAsAGameAndAWin)
{
    progress.onGameWon(87);

    EXPECT_EQ(progress.getGamesPlayed(), 1);
    EXPECT_EQ(progress.getWins(), 1);
    EXPECT_EQ(progress.getDeaths(), 0);
}

TEST_F(ProgressServiceTests, ANewScoreChangesNothingByItself)
{
    progress.onScoreChanged(12);

    EXPECT_EQ(progress.getApplesBalance(), 0);
    EXPECT_EQ(progress.getHighScore(GameModeId::Classic, BoardSize::Medium), 0);
}

TEST_F(ProgressServiceTests, SpendingTakesFromTheWallet)
{
    progress.onAppleEaten();
    progress.onAppleEaten();
    progress.onAppleEaten();

    EXPECT_TRUE(progress.trySpendApples(2));
    EXPECT_FALSE(progress.trySpendApples(2));

    EXPECT_EQ(progress.getApplesBalance(), 1);
    EXPECT_EQ(progress.getApplesLifetime(), 3);
}

TEST_F(ProgressServiceTests, TheHighScoreIsKeptForEveryBoardSize)
{
    progress.updateHighScore(GameModeId::Classic, BoardSize::Small, 11);
    progress.updateHighScore(GameModeId::Classic, BoardSize::Small, 4);

    EXPECT_EQ(progress.getHighScore(GameModeId::Classic, BoardSize::Small), 11);
    EXPECT_EQ(progress.getHighScore(GameModeId::Classic, BoardSize::Large), 0);
}

TEST_F(ProgressServiceTests, WhatItCountsIsSavedInTheProfile)
{
    progress.onAppleEaten();
    progress.onGameOver(1);

    const ProfileStore reloaded(file.path());

    EXPECT_EQ(reloaded.getApplesBalance(), 1);
    EXPECT_EQ(reloaded.getGamesPlayed(), 1);
    EXPECT_EQ(reloaded.getDeaths(), 1);
}
}
