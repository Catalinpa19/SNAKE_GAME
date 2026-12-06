#include "ProfileTestSupport.h"
#include "SnakeLogic/src/Game/AchievementService.h"
#include "SnakeLogic/src/Game/ProgressService.h"

#include <gmock/gmock.h>

#include <algorithm>
#include <memory>
#include <stdexcept>

namespace
{
using namespace SnakeLogic;
using ::testing::InSequence;
using ::testing::StrictMock;
using SnakeTestSupport::MockAchievementObserver;
using SnakeTestSupport::TempProfile;

class AchievementServiceTests : public ::testing::Test
{
protected:
    // What the game does when the snake eats: the progress is told first, then the achievements.
    void eat(int apples)
    {
        for (int i = 0; i < apples; ++i)
        {
            progress.onAppleEaten();
            achievements.onAppleEaten();
        }
    }

    void lose(int rounds)
    {
        for (int i = 0; i < rounds; ++i)
        {
            progress.onGameOver(0);
            achievements.onGameOver(0);
        }
    }

    void win(int rounds)
    {
        for (int i = 0; i < rounds; ++i)
        {
            progress.onGameWon(0);
            achievements.onGameWon(0);
        }
    }

    AchievementInfo find(Achievement id) const
    {
        const auto all = achievements.getAchievements();
        return *std::ranges::find(all, id, &AchievementInfo::id);
    }

    TempProfile file;
    std::shared_ptr<ProfileStore> profile = std::make_shared<ProfileStore>(file.path());
    ProgressService progress{profile};
    AchievementService achievements{profile};
    StrictMock<MockAchievementObserver> observer;
};

TEST(AchievementServiceCreationTests, RejectsAMissingProfile)
{
    EXPECT_THROW(AchievementService(nullptr), std::invalid_argument);
}

TEST_F(AchievementServiceTests, ThereAreThirteenAchievementsAndNoneIsUnlockedAtFirst)
{
    const auto all = achievements.getAchievements();

    EXPECT_EQ(all.size(), 13u);
    EXPECT_TRUE(std::ranges::none_of(all, &AchievementInfo::unlocked));
}

TEST_F(AchievementServiceTests, EveryAchievementHasATextAndExactlyOneKindOfReward)
{
    for (const AchievementInfo& achievement : achievements.getAchievements())
    {
        SCOPED_TRACE(achievement.name);
        EXPECT_FALSE(achievement.name.empty());
        EXPECT_FALSE(achievement.description.empty());

        const bool paysAColor = achievement.rewardColor >= 0;
        const bool paysDrumsticks = achievement.rewardDrumsticks > 0;
        EXPECT_NE(paysAColor, paysDrumsticks);
    }
}

TEST_F(AchievementServiceTests, EatingUnlocksTheAchievementsOfTheTotalInOrder)
{
    achievements.addObserver(&observer);
    InSequence order;
    for (const Achievement expected : {Achievement::Eat1, Achievement::Eat3, Achievement::Eat5, Achievement::Eat10,
                                       Achievement::Eat25, Achievement::Eat50, Achievement::Eat100})
        EXPECT_CALL(observer, onAchievementUnlocked(expected));

    eat(100);
}

TEST_F(AchievementServiceTests, NothingIsUnlockedBeforeTheNumberIsReached)
{
    achievements.addObserver(&observer);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat1));
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat3));

    eat(4);

    EXPECT_TRUE(find(Achievement::Eat3).unlocked);
    EXPECT_FALSE(find(Achievement::Eat5).unlocked);
}

TEST_F(AchievementServiceTests, AnAchievementIsReportedOnlyOnce)
{
    achievements.addObserver(&observer);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat1));

    eat(2);
}

TEST_F(AchievementServiceTests, ANewColorIsTheRewardOfAnAchievement)
{
    EXPECT_FALSE(profile->isColorUnlocked(ColorKind::Snake, static_cast<int>(SnakeColor::Red)));
    achievements.addObserver(&observer);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat1));

    eat(1);

    EXPECT_TRUE(profile->isColorUnlocked(ColorKind::Snake, static_cast<int>(SnakeColor::Red)));
}

TEST_F(AchievementServiceTests, LosingUnlocksTheAchievementsOfTheDeaths)
{
    achievements.addObserver(&observer);
    InSequence order;
    for (const Achievement expected : {Achievement::Die1, Achievement::Die5, Achievement::Die25})
        EXPECT_CALL(observer, onAchievementUnlocked(expected));

    lose(25);
}

TEST_F(AchievementServiceTests, WinningUnlocksTheAchievementsOfTheWinsAndPaysDrumsticks)
{
    achievements.addObserver(&observer);
    InSequence order;
    for (const Achievement expected : {Achievement::Win1, Achievement::Win5, Achievement::Win10})
        EXPECT_CALL(observer, onAchievementUnlocked(expected));

    win(10);

    EXPECT_EQ(profile->getApplesBalance(), 30 + 60 + 100);
}

TEST_F(AchievementServiceTests, TheDrumsticksOfARewardDoNotCountAsEaten)
{
    achievements.addObserver(&observer);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Win1));

    win(1);

    EXPECT_EQ(profile->getApplesBalance(), 30);
    EXPECT_EQ(profile->getApplesLifetime(), 0);
}

TEST_F(AchievementServiceTests, ANewScoreUnlocksNothing)
{
    achievements.addObserver(&observer);

    achievements.onScoreChanged(50);
}

TEST_F(AchievementServiceTests, EveryObserverIsToldOnceEvenIfAddedTwice)
{
    StrictMock<MockAchievementObserver> other;
    achievements.addObserver(&observer);
    achievements.addObserver(&observer);
    achievements.addObserver(&other);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat1));
    EXPECT_CALL(other, onAchievementUnlocked(Achievement::Eat1));

    eat(1);
}

TEST_F(AchievementServiceTests, ARemovedObserverIsNotToldAnymore)
{
    StrictMock<MockAchievementObserver> removed;
    achievements.addObserver(&removed);
    achievements.addObserver(&observer);
    achievements.removeObserver(&removed);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat1));

    eat(1);
}

TEST_F(AchievementServiceTests, ANullObserverIsIgnored)
{
    achievements.addObserver(nullptr);
    achievements.removeObserver(nullptr);
    achievements.addObserver(&observer);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat1));

    eat(1);
}

TEST_F(AchievementServiceTests, WhatWasUnlockedIsRemembered)
{
    achievements.addObserver(&observer);
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Die1));
    lose(1);

    const auto reloaded = std::make_shared<ProfileStore>(file.path());
    const AchievementService again(reloaded);
    const auto all = again.getAchievements();

    EXPECT_TRUE(std::ranges::find(all, Achievement::Die1, &AchievementInfo::id)->unlocked);
    EXPECT_FALSE(std::ranges::find(all, Achievement::Die5, &AchievementInfo::id)->unlocked);
}
}
