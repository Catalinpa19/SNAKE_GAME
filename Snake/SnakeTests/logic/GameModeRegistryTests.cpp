#include "SnakeLogic/src/Game/ClassicMode.h"
#include "SnakeLogic/src/Game/GameModeRegistry.h"

#include <gtest/gtest.h>

#include <memory>

namespace
{
using namespace SnakeLogic;

// The registry is one object for the whole program, so every test registers a mode of its own.
GameModeId newModeId(int number)
{
    return static_cast<GameModeId>(100 + number);
}

TEST(GameModeRegistryTests, IsASingleObject)
{
    EXPECT_EQ(&GameModeRegistry::instance(), &GameModeRegistry::instance());
}

TEST(GameModeRegistryTests, KnowsTheClassicMode)
{
    const auto mode = GameModeRegistry::instance().create(GameModeId::Classic);

    ASSERT_NE(mode, nullptr);
    EXPECT_NE(dynamic_cast<ClassicMode*>(mode.get()), nullptr);
}

TEST(GameModeRegistryTests, EveryCallCreatesANewMode)
{
    const auto first = GameModeRegistry::instance().create(GameModeId::Classic);
    const auto second = GameModeRegistry::instance().create(GameModeId::Classic);

    EXPECT_NE(first.get(), second.get());
}

TEST(GameModeRegistryTests, AnUnknownModeCannotBeCreated)
{
    EXPECT_EQ(GameModeRegistry::instance().create(newModeId(1)), nullptr);
}

TEST(GameModeRegistryTests, ANewModeCanBeRegisteredAndCreated)
{
    auto& registry = GameModeRegistry::instance();

    EXPECT_TRUE(registry.registerMode(newModeId(2), [] { return std::make_unique<ClassicMode>(); }));

    EXPECT_NE(registry.create(newModeId(2)), nullptr);
}

TEST(GameModeRegistryTests, ARegisteredModeCannotBeReplaced)
{
    auto& registry = GameModeRegistry::instance();

    EXPECT_FALSE(registry.registerMode(GameModeId::Classic, [] { return std::make_unique<ClassicMode>(); }));
    EXPECT_TRUE(registry.registerMode(newModeId(3), [] { return std::make_unique<ClassicMode>(); }));
    EXPECT_FALSE(registry.registerMode(newModeId(3), [] { return std::make_unique<ClassicMode>(); }));
}

TEST(GameModeRegistryTests, AModeWithoutACreatorIsRefused)
{
    auto& registry = GameModeRegistry::instance();

    EXPECT_FALSE(registry.registerMode(newModeId(4), nullptr));
    EXPECT_EQ(registry.create(newModeId(4)), nullptr);
}
}
