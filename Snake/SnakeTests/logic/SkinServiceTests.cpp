#include "ProfileTestSupport.h"
#include "SnakeLogic/src/Game/SkinService.h"

#include <gmock/gmock.h>

#include <algorithm>
#include <memory>
#include <stdexcept>

namespace
{
using namespace SnakeLogic;
using ::testing::Return;
using ::testing::StrictMock;
using SnakeTestSupport::MockProgressService;
using SnakeTestSupport::TempProfile;

constexpr int kPurple = static_cast<int>(SnakeColor::Purple); // costs 50 in the shop
constexpr int kRed = static_cast<int>(SnakeColor::Red);       // reward of an achievement
constexpr int kBone = static_cast<int>(MapColor::Bone);       // costs 100 in the shop

class SkinServiceTests : public ::testing::Test
{
protected:
    SkinInfo find(ColorKind kind, int color) const
    {
        const auto skins = service.getAvailableSkins();
        return *std::ranges::find_if(skins, [&](const SkinInfo& skin) { return skin.kind == kind && skin.color == color; });
    }

    TempProfile file;
    std::shared_ptr<ProfileStore> profile = std::make_shared<ProfileStore>(file.path());
    std::shared_ptr<StrictMock<MockProgressService>> progress = std::make_shared<StrictMock<MockProgressService>>();
    SkinService service{profile, progress};
};

TEST(SkinServiceCreationTests, RejectsMissingDependencies)
{
    const TempProfile file;
    const auto profile = std::make_shared<ProfileStore>(file.path());
    const auto progress = std::make_shared<StrictMock<MockProgressService>>();

    EXPECT_THROW(SkinService(nullptr, progress), std::invalid_argument);
    EXPECT_THROW(SkinService(profile, nullptr), std::invalid_argument);
}

TEST_F(SkinServiceTests, ListsTenColorsForTheSnakeAndTenForTheMap)
{
    const auto skins = service.getAvailableSkins();

    EXPECT_EQ(skins.size(), 20u);
    for (const ColorKind kind : {ColorKind::Snake, ColorKind::Map})
    {
        for (int color = 0; color < 10; ++color)
        {
            const int count = static_cast<int>(std::ranges::count_if(
                skins, [&](const SkinInfo& skin) { return skin.kind == kind && skin.color == color; }));
            EXPECT_EQ(count, 1) << "kind " << static_cast<int>(kind) << " color " << color;
        }
    }
}

TEST_F(SkinServiceTests, OnlyShopColorsHaveAPrice)
{
    for (const SkinInfo& skin : service.getAvailableSkins())
    {
        SCOPED_TRACE(skin.name);
        EXPECT_FALSE(skin.name.empty());
        EXPECT_EQ(skin.source == ColorSource::Shop, skin.price > 0);
    }
    EXPECT_EQ(find(ColorKind::Snake, kPurple).price, 50);
    EXPECT_EQ(find(ColorKind::Map, kBone).price, 100);
}

TEST_F(SkinServiceTests, AtFirstOnlyTheDefaultColorsAreUnlockedAndEquipped)
{
    for (const SkinInfo& skin : service.getAvailableSkins())
    {
        SCOPED_TRACE(skin.name);
        EXPECT_EQ(skin.unlocked, skin.color == 0);
        EXPECT_EQ(skin.equipped, skin.color == 0);
        EXPECT_EQ(skin.source == ColorSource::Default, skin.color == 0);
    }
}

TEST_F(SkinServiceTests, ABoughtColorCostsItsPrice)
{
    EXPECT_CALL(*progress, trySpendApples(50)).WillOnce(Return(true));

    EXPECT_TRUE(service.unlockColor(ColorKind::Snake, kPurple));

    EXPECT_TRUE(find(ColorKind::Snake, kPurple).unlocked);
}

TEST_F(SkinServiceTests, WithoutEnoughDrumsticksTheColorStaysLocked)
{
    EXPECT_CALL(*progress, trySpendApples(100)).WillOnce(Return(false));

    EXPECT_FALSE(service.unlockColor(ColorKind::Map, kBone));

    EXPECT_FALSE(find(ColorKind::Map, kBone).unlocked);
}

TEST_F(SkinServiceTests, AColorIsNotPaidForTwice)
{
    EXPECT_CALL(*progress, trySpendApples(50)).WillOnce(Return(true));

    EXPECT_TRUE(service.unlockColor(ColorKind::Snake, kPurple));
    EXPECT_TRUE(service.unlockColor(ColorKind::Snake, kPurple));
}

TEST_F(SkinServiceTests, TheDefaultColorIsFree)
{
    EXPECT_TRUE(service.unlockColor(ColorKind::Snake, 0));
    EXPECT_TRUE(service.unlockColor(ColorKind::Map, 0));
}

TEST_F(SkinServiceTests, AchievementColorsCannotBeBought)
{
    EXPECT_EQ(find(ColorKind::Snake, kRed).source, ColorSource::Achievement);

    EXPECT_FALSE(service.unlockColor(ColorKind::Snake, kRed));
}

TEST_F(SkinServiceTests, AchievementColorsAreUnlockedThroughTheProfile)
{
    profile->unlockColor(ColorKind::Snake, kRed);

    EXPECT_TRUE(service.unlockColor(ColorKind::Snake, kRed));
    EXPECT_TRUE(find(ColorKind::Snake, kRed).unlocked);
}

TEST_F(SkinServiceTests, ColorsThatDoNotExistAreRefused)
{
    EXPECT_FALSE(service.unlockColor(ColorKind::Snake, 99));
    EXPECT_FALSE(service.unlockColor(ColorKind::Map, -1));
    EXPECT_FALSE(service.equipColor(ColorKind::Snake, 99));
    EXPECT_FALSE(service.equipColor(ColorKind::Map, -1));
}

TEST_F(SkinServiceTests, OnlyAnUnlockedColorCanBeEquipped)
{
    EXPECT_FALSE(service.equipColor(ColorKind::Snake, kPurple));
    EXPECT_EQ(service.getEquippedColor(ColorKind::Snake), 0);

    profile->unlockColor(ColorKind::Snake, kPurple);
    EXPECT_TRUE(service.equipColor(ColorKind::Snake, kPurple));

    EXPECT_EQ(service.getEquippedColor(ColorKind::Snake), kPurple);
    EXPECT_TRUE(find(ColorKind::Snake, kPurple).equipped);
    EXPECT_FALSE(find(ColorKind::Snake, 0).equipped);
}

TEST_F(SkinServiceTests, TheEquippedColorsAreKeptForTheSnakeAndTheMapSeparately)
{
    profile->unlockColor(ColorKind::Map, kBone);

    EXPECT_TRUE(service.equipColor(ColorKind::Map, kBone));

    EXPECT_EQ(service.getEquippedColor(ColorKind::Map), kBone);
    EXPECT_EQ(service.getEquippedColor(ColorKind::Snake), 0);
}
}
