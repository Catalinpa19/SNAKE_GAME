#include "Factory.h"

#include <gtest/gtest.h>

#include <stdexcept>

namespace
{
using namespace SnakeLogic;

TEST(FactoryLogicTests, CreatesAClassicGame)
{
    const auto game = Factory::createGame({.mode = GameModeId::Classic, .appleCount = 0}, {});
    ASSERT_NE(game, nullptr);
    EXPECT_EQ(game->getState(), GameState::Ready);
}

TEST(FactoryLogicTests, RejectsAnUnknownGameMode)
{
    GameSettings settings;
    settings.mode = static_cast<GameModeId>(999);
    EXPECT_THROW(Factory::createGame(settings, {}), std::invalid_argument);
}
}
