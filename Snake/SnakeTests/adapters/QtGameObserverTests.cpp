#include "adapters/QtGameObserver.h"

#include "support/TestServices.h"

#include <gmock/gmock.h>

#include <vector>

using SnakeLogic::Achievement;

TEST(QtGameObserver, ReportsTheAchievementUnlockedByTheService)
{
    TestServices logic;
    QtGameObserver observer;
    std::vector<Achievement> unlocked;
    QObject::connect(&observer, &QtGameObserver::achievementUnlocked, &observer,
                     [&](Achievement achievement) { unlocked.push_back(achievement); });
    logic.services.achievements->addObserver(&observer);

    logic.eatDrumsticks(1);
    logic.services.achievements->onAppleEaten();
    logic.services.achievements->removeObserver(&observer);

    EXPECT_THAT(unlocked, ::testing::ElementsAre(Achievement::Eat1));
}

TEST(QtGameObserver, ReportsTheEndOfARealRound)
{
    TestServices logic;
    QtGameObserver observer;
    std::vector<int> finalScores;
    int score = 0;
    QObject::connect(&observer, &QtGameObserver::gameOver, &observer, [&](int value) { finalScores.push_back(value); });
    QObject::connect(&observer, &QtGameObserver::scoreChanged, &observer, [&](int value) { score = value; });

    const auto round = SnakeLogic::Factory::createGame({}, logic.services);
    round->addObserver(&observer);
    round->start();
    // The snake starts towards the right and nobody turns it, so it ends in the wall.
    for (int tick = 0; tick < 100; ++tick)
        round->tick();

    EXPECT_EQ(round->getState(), SnakeLogic::GameState::GameOver);
    EXPECT_THAT(finalScores, ::testing::ElementsAre(round->getScore()));
    EXPECT_EQ(score, round->getScore());
}
