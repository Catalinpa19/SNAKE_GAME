#include "Factory.h"
#include "GameTestSupport.h"
#include "ProfileTestSupport.h"
#include "SnakeLogic/src/Game/Game.h"

#include <gmock/gmock.h>

#include <algorithm>
#include <memory>
#include <set>
#include <utility>

namespace
{
using namespace SnakeLogic;
using ::testing::InSequence;
using ::testing::StrictMock;
using SnakeTestSupport::FixedAppleMode;
using SnakeTestSupport::MockAchievementObserver;
using SnakeTestSupport::TempProfile;

constexpr int kPurple = static_cast<int>(SnakeColor::Purple);

TEST(ServicesIntegrationTests, CreatesEveryService)
{
    const TempProfile file;

    const Services services = Factory::createServices(file.path());

    EXPECT_NE(services.progress, nullptr);
    EXPECT_NE(services.skins, nullptr);
    EXPECT_NE(services.achievements, nullptr);
}

TEST(ServicesIntegrationTests, TheServicesShareOneProfile)
{
    const TempProfile file;
    const Services services = Factory::createServices(file.path());
    for (int i = 0; i < 60; ++i)
        services.progress->onAppleEaten();

    EXPECT_TRUE(services.skins->unlockColor(ColorKind::Snake, kPurple));

    EXPECT_EQ(services.progress->getApplesBalance(), 10);
    EXPECT_TRUE(services.skins->getAvailableSkins()[kPurple].unlocked);
}

TEST(ServicesIntegrationTests, NotEnoughDrumsticksMeansNoPurchase)
{
    const TempProfile file;
    const Services services = Factory::createServices(file.path());
    for (int i = 0; i < 49; ++i)
        services.progress->onAppleEaten();

    EXPECT_FALSE(services.skins->unlockColor(ColorKind::Snake, kPurple));

    EXPECT_EQ(services.progress->getApplesBalance(), 49);
}

TEST(ServicesIntegrationTests, EverythingSurvivesARestart)
{
    const TempProfile file;
    {
        const Services services = Factory::createServices(file.path());
        for (int i = 0; i < 60; ++i)
        {
            services.progress->onAppleEaten();
            services.achievements->onAppleEaten();
        }
        services.skins->unlockColor(ColorKind::Snake, kPurple);
        services.skins->equipColor(ColorKind::Snake, kPurple);
        services.progress->updateHighScore(GameModeId::Classic, BoardSize::Small, 12);
    }

    const Services again = Factory::createServices(file.path());

    EXPECT_EQ(again.progress->getApplesBalance(), 10);
    EXPECT_EQ(again.progress->getApplesLifetime(), 60);
    EXPECT_EQ(again.progress->getHighScore(GameModeId::Classic, BoardSize::Small), 12);
    EXPECT_EQ(again.skins->getEquippedColor(ColorKind::Snake), kPurple);
    const auto achievements = again.achievements->getAchievements();
    EXPECT_TRUE(std::ranges::find(achievements, Achievement::Eat50, &AchievementInfo::id)->unlocked);
    EXPECT_FALSE(std::ranges::find(achievements, Achievement::Eat100, &AchievementInfo::id)->unlocked);
}

TEST(ServicesIntegrationTests, EveryAchievementColorIsTheRewardOfExactlyOneAchievement)
{
    const TempProfile file;
    const Services services = Factory::createServices(file.path());

    std::multiset<std::pair<int, int>> rewards;
    for (const AchievementInfo& achievement : services.achievements->getAchievements())
    {
        if (achievement.rewardColor >= 0)
            rewards.insert({static_cast<int>(achievement.rewardKind), achievement.rewardColor});
    }

    for (const SkinInfo& skin : services.skins->getAvailableSkins())
    {
        SCOPED_TRACE(skin.name);
        const auto count = rewards.count({static_cast<int>(skin.kind), skin.color});
        EXPECT_EQ(count, skin.source == ColorSource::Achievement ? 1u : 0u);
    }
}

TEST(ServicesIntegrationTests, ALostRoundIsRecordedAndUnlocksAchievements)
{
    const TempProfile file;
    const Services services = Factory::createServices(file.path());
    StrictMock<MockAchievementObserver> observer;
    services.achievements->addObserver(&observer);
    InSequence order;
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Eat1));
    EXPECT_CALL(observer, onAchievementUnlocked(Achievement::Die1));

    // The snake eats one drumstick, then goes on to the wall.
    Game game({.board = BoardSize::Small}, services, std::make_unique<FixedAppleMode>());
    game.start();
    for (int tick = 0; tick < 10; ++tick)
        game.tick();

    ASSERT_EQ(game.getState(), GameState::GameOver);
    EXPECT_EQ(services.progress->getApplesBalance(), 1);
    EXPECT_EQ(services.progress->getApplesLifetime(), 1);
    EXPECT_EQ(services.progress->getGamesPlayed(), 1);
    EXPECT_EQ(services.progress->getDeaths(), 1);
    EXPECT_EQ(services.progress->getHighScore(GameModeId::Classic, BoardSize::Small), 1);
    EXPECT_TRUE(services.skins->getAvailableSkins()[10 + static_cast<int>(MapColor::Ash)].unlocked);
    services.achievements->removeObserver(&observer);
}

TEST(ServicesIntegrationTests, TheHighScoreBelongsToTheBoardSizeOfTheRound)
{
    const TempProfile file;
    const Services services = Factory::createServices(file.path());

    Game game({.board = BoardSize::Large}, services, std::make_unique<FixedAppleMode>(Position{10, 13}));
    game.start();
    for (int tick = 0; tick < 30; ++tick)
        game.tick();

    EXPECT_EQ(services.progress->getHighScore(GameModeId::Classic, BoardSize::Large), 1);
    EXPECT_EQ(services.progress->getHighScore(GameModeId::Classic, BoardSize::Small), 0);
}

TEST(ServicesIntegrationTests, AnAbandonedRoundIsNotRecorded)
{
    const TempProfile file;
    const Services services = Factory::createServices(file.path());

    Game game({.board = BoardSize::Small}, services, std::make_unique<FixedAppleMode>());
    game.start();
    game.tick();
    game.abandon();

    EXPECT_EQ(game.getState(), GameState::GameOver);
    EXPECT_EQ(services.progress->getGamesPlayed(), 0);
    EXPECT_EQ(services.progress->getHighScore(GameModeId::Classic, BoardSize::Small), 0);
    EXPECT_EQ(services.progress->getApplesBalance(), 1);
}
}
