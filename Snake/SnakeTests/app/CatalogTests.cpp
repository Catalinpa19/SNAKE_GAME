#include "app/Catalog.h"

#include "app/UiState.h"
#include "support/TestServices.h"

#include <gtest/gtest.h>

TEST(Catalog, EveryColorOfTheLogicHasPresentationData)
{
    TestServices logic;

    for (const SkinInfo& skin : logic.services.skins->getAvailableSkins())
    {
        SCOPED_TRACE(skin.name);
        const ItemInfo info = Catalog::colorInfo(skin);

        EXPECT_TRUE(info.label.startsWith(QString::fromStdString(skin.name)));
        EXPECT_FALSE(info.art.name.isEmpty());
        EXPECT_NE(Catalog::palette(skin.kind, skin.color).base, 0u);
    }
}

TEST(Catalog, WinningAchievementsGetTheTrophy)
{
    TestServices logic;

    for (const AchievementInfo& achievement : logic.services.achievements->getAchievements())
    {
        SCOPED_TRACE(achievement.name);
        EXPECT_EQ(Catalog::achievementIcon(achievement) == "trophy", achievement.rewardDrumsticks > 0);
    }
}

TEST(Catalog, DrumstickRewardShowsTheAmount)
{
    const ItemInfo info = Catalog::drumstickReward(30);

    EXPECT_EQ(info.label, "+30 drumsticks");
    EXPECT_EQ(info.art.name, "drumstick");
}

TEST(Catalog, EverySettingHasAName)
{
    for (const GameSpeed speed : Catalog::kSpeeds)
        EXPECT_FALSE(Catalog::speedName(speed).isEmpty());
    for (const BoardSize board : Catalog::kBoardSizes)
        EXPECT_FALSE(Catalog::boardSizeName(board).isEmpty());
    EXPECT_EQ(Catalog::modeName(GameModeId::Classic), "Classic");
}

TEST(Catalog, UnknownFruitCountIsRejected)
{
    for (int i = 0; i < static_cast<int>(Catalog::kFruitCounts.size()); ++i)
        EXPECT_EQ(Catalog::fruitCountIndex(Catalog::kFruitCounts[i]), i);

    EXPECT_EQ(Catalog::fruitCountIndex(2), -1);
}
