#include "app/UiState.h"

#include "support/TestServices.h"

#include <gtest/gtest.h>

#include <algorithm>

TEST(UiState, LoadsANewProfileFromTheServices)
{
    TestServices logic;
    UiState state;

    state.load(logic.services);

    EXPECT_EQ(state.applesBalance, 0);
    EXPECT_EQ(state.bestScore, 0);
    EXPECT_EQ(state.achievements.size(), 13u);
    EXPECT_TRUE(std::ranges::none_of(state.achievements, &AchievementInfo::unlocked));
}

TEST(UiState, OnlyTheEquippedColorsAreUnlockedAtFirst)
{
    TestServices logic;
    UiState state;

    state.load(logic.services);

    for (const ColorKind kind : kColorKinds)
    {
        for (const SkinInfo& skin : state.colors(kind))
            EXPECT_EQ(skin.unlocked, skin.color == state.equipped(kind));
    }
}

TEST(UiState, TheHighScoreFollowsTheBoardSize)
{
    TestServices logic;
    logic.services.progress->updateHighScore(GameModeId::Classic, BoardSize::Large, 7);
    UiState state;

    state.load(logic.services);
    EXPECT_EQ(state.bestScore, 0);

    state.settings.board = BoardSize::Large;
    state.load(logic.services);
    EXPECT_EQ(state.bestScore, 7);
}
