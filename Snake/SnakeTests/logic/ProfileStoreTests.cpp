#include "ProfileTestSupport.h"
#include "SnakeLogic/src/Game/ProfileStore.h"

#include <gmock/gmock.h>

#include <filesystem>

namespace
{
using namespace SnakeLogic;
using ::testing::ElementsAre;
using SnakeTestSupport::TempProfile;

constexpr int kPurple = static_cast<int>(SnakeColor::Purple);
constexpr int kRed = static_cast<int>(SnakeColor::Red);

TEST(ProfileStoreTests, StartsWithAnEmptyProfileAndCreatesTheFile)
{
    const TempProfile profile;
    const ProfileStore store(profile.path());

    EXPECT_EQ(store.getApplesBalance(), 0);
    EXPECT_EQ(store.getApplesLifetime(), 0);
    EXPECT_EQ(store.getGamesPlayed(), 0);
    EXPECT_EQ(store.getDeaths(), 0);
    EXPECT_EQ(store.getWins(), 0);
    EXPECT_EQ(store.getEquippedColor(ColorKind::Snake), static_cast<int>(SnakeColor::Blue));
    EXPECT_EQ(store.getEquippedColor(ColorKind::Map), static_cast<int>(MapColor::Sand));
    EXPECT_THAT(store.getUnlockedColors(ColorKind::Snake), ElementsAre(0));
    EXPECT_THAT(store.getUnlockedColors(ColorKind::Map), ElementsAre(0));
    EXPECT_TRUE(store.getUnlockedAchievements().empty());
    EXPECT_TRUE(profile.exists());
}

TEST(ProfileStoreTests, WithoutAPathEverythingStaysInMemory)
{
    ProfileStore store("");
    store.addApple();
    store.incrementWins();

    EXPECT_EQ(store.getApplesBalance(), 1);
    EXPECT_EQ(store.getWins(), 1);
}

TEST(ProfileStoreTests, ACorruptFileGivesAFreshProfile)
{
    const TempProfile profile;
    profile.write("{{ this is not json [");

    const ProfileStore store(profile.path());

    EXPECT_EQ(store.getApplesBalance(), 0);
    EXPECT_EQ(store.getWins(), 0);
    EXPECT_THAT(store.getUnlockedColors(ColorKind::Snake), ElementsAre(0));
}

TEST(ProfileStoreTests, ANewFolderIsCreatedForTheFile)
{
    const TempProfile profile;
    const std::string nested = (std::filesystem::path(profile.path()).parent_path() / "a" / "b" / "profile.json").string();

    ProfileStore store(nested);
    store.addApple();

    EXPECT_TRUE(std::filesystem::exists(nested));
}

TEST(ProfileStoreTests, ASaveLeavesNoTemporaryFile)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    store.addApple();

    EXPECT_FALSE(std::filesystem::exists(profile.temporaryPath()));
}

TEST(ProfileStoreTests, AFileThatCannotBeWrittenDoesNotBreakTheStore)
{
    const TempProfile profile;
    profile.write("not a folder");
    ProfileStore store(profile.path() + "/profile.json");

    store.addApple();

    EXPECT_EQ(store.getApplesBalance(), 1);
}

TEST(ProfileStoreTests, EveryChangeSurvivesARestart)
{
    const TempProfile profile;
    {
        ProfileStore store(profile.path());
        store.addApples(80);
        store.incrementGamesPlayed();
        store.incrementDeaths();
        store.incrementWins();
        store.unlockColor(ColorKind::Snake, kPurple);
        store.equipColor(ColorKind::Snake, kPurple);
        store.unlockColor(ColorKind::Map, static_cast<int>(MapColor::Clay));
        store.unlockAchievement(Achievement::Eat3);
        store.updateHighScore(GameModeId::Classic, BoardSize::Large, 21);
    }

    const ProfileStore store(profile.path());

    EXPECT_EQ(store.getApplesBalance(), 80);
    EXPECT_EQ(store.getApplesLifetime(), 80);
    EXPECT_EQ(store.getGamesPlayed(), 1);
    EXPECT_EQ(store.getDeaths(), 1);
    EXPECT_EQ(store.getWins(), 1);
    EXPECT_EQ(store.getEquippedColor(ColorKind::Snake), kPurple);
    EXPECT_TRUE(store.isColorUnlocked(ColorKind::Snake, kPurple));
    EXPECT_TRUE(store.isColorUnlocked(ColorKind::Map, static_cast<int>(MapColor::Clay)));
    EXPECT_TRUE(store.isAchievementUnlocked(Achievement::Eat3));
    EXPECT_EQ(store.getHighScore(GameModeId::Classic, BoardSize::Large), 21);
}

TEST(ProfileStoreTests, OddValuesInTheFileAreCorrected)
{
    const TempProfile profile;
    profile.write(R"({
        "applesBalance": 99999999999999,
        "wins": -5,
        "unknown": 1,
        "equippedSnakeColor": 7,
        "unlockedSnakeColors": [0, 77, -1, 0],
        "highScores": {"1": -3, "2": 8}
    })");

    const ProfileStore store(profile.path());

    EXPECT_EQ(store.getApplesBalance(), 0);
    EXPECT_EQ(store.getWins(), 0);
    EXPECT_EQ(store.getEquippedColor(ColorKind::Snake), static_cast<int>(SnakeColor::Blue));
    EXPECT_THAT(store.getUnlockedColors(ColorKind::Snake), ElementsAre(0));
    EXPECT_EQ(store.getHighScore(GameModeId::Classic, BoardSize::Medium), 0);
    EXPECT_EQ(store.getHighScore(GameModeId::Classic, BoardSize::Large), 8);
}

TEST(ProfileStoreTests, TheDefaultColorsAreAlwaysUnlocked)
{
    const TempProfile profile;
    profile.write(R"({"unlockedSnakeColors": [2], "unlockedMapColors": []})");

    const ProfileStore store(profile.path());

    EXPECT_TRUE(store.isColorUnlocked(ColorKind::Snake, static_cast<int>(SnakeColor::Blue)));
    EXPECT_TRUE(store.isColorUnlocked(ColorKind::Snake, kPurple));
    EXPECT_TRUE(store.isColorUnlocked(ColorKind::Map, static_cast<int>(MapColor::Sand)));
}

TEST(ProfileStoreTests, AnEquippedColorThatIsNotUnlockedFallsBackToTheDefault)
{
    const TempProfile profile;
    profile.write(R"({"equippedMapColor": 4})");

    const ProfileStore store(profile.path());

    EXPECT_EQ(store.getEquippedColor(ColorKind::Map), static_cast<int>(MapColor::Sand));
}

TEST(ProfileStoreTests, AchievementsInTheFileAreCheckedAndNotRepeated)
{
    const TempProfile profile;
    profile.write(R"({"unlockedAchievements": [0, 0, 5, 99, -2]})");

    const ProfileStore store(profile.path());

    EXPECT_THAT(store.getUnlockedAchievements(), ElementsAre(Achievement::Eat1, Achievement::Eat50));
}

TEST(ProfileStoreTests, EatingAddsToTheWalletAndToTheTotal)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    store.addApple();
    store.addApples(5);

    EXPECT_EQ(store.getApplesBalance(), 6);
    EXPECT_EQ(store.getApplesLifetime(), 6);
}

TEST(ProfileStoreTests, AddingNothingOrLessChangesNothing)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    store.addApples(0);
    store.addApples(-3);
    store.addBonusApples(0);
    store.addBonusApples(-3);

    EXPECT_EQ(store.getApplesBalance(), 0);
    EXPECT_EQ(store.getApplesLifetime(), 0);
}

TEST(ProfileStoreTests, BonusDrumsticksDoNotCountAsEaten)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    store.addBonusApples(30);

    EXPECT_EQ(store.getApplesBalance(), 30);
    EXPECT_EQ(store.getApplesLifetime(), 0);
}

TEST(ProfileStoreTests, SpendingTakesFromTheWalletOnly)
{
    const TempProfile profile;
    ProfileStore store(profile.path());
    store.addApples(30);

    EXPECT_TRUE(store.trySpendApples(10));

    EXPECT_EQ(store.getApplesBalance(), 20);
    EXPECT_EQ(store.getApplesLifetime(), 30);
}

TEST(ProfileStoreTests, SpendingMoreThanTheWalletOrANegativeAmountIsRefused)
{
    const TempProfile profile;
    ProfileStore store(profile.path());
    store.addApples(30);

    EXPECT_FALSE(store.trySpendApples(31));
    EXPECT_FALSE(store.trySpendApples(-1));

    EXPECT_EQ(store.getApplesBalance(), 30);
}

TEST(ProfileStoreTests, SpendingExactlyTheWalletEmptiesIt)
{
    const TempProfile profile;
    ProfileStore store(profile.path());
    store.addApples(30);

    EXPECT_TRUE(store.trySpendApples(30));
    EXPECT_TRUE(store.trySpendApples(0));

    EXPECT_EQ(store.getApplesBalance(), 0);
}

TEST(ProfileStoreTests, TheCountersGoUpByOne)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    store.incrementGamesPlayed();
    store.incrementGamesPlayed();
    store.incrementDeaths();
    store.incrementWins();

    EXPECT_EQ(store.getGamesPlayed(), 2);
    EXPECT_EQ(store.getDeaths(), 1);
    EXPECT_EQ(store.getWins(), 1);
}

TEST(ProfileStoreTests, HighScoresAreKeptForEveryBoardSizeAndOnlyGoUp)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    store.updateHighScore(GameModeId::Classic, BoardSize::Small, 5);
    store.updateHighScore(GameModeId::Classic, BoardSize::Large, 9);
    store.updateHighScore(GameModeId::Classic, BoardSize::Small, 3);
    store.updateHighScore(GameModeId::Classic, BoardSize::Small, -4);
    store.updateHighScore(GameModeId::Classic, BoardSize::Small, 7);

    EXPECT_EQ(store.getHighScore(GameModeId::Classic, BoardSize::Small), 7);
    EXPECT_EQ(store.getHighScore(GameModeId::Classic, BoardSize::Medium), 0);
    EXPECT_EQ(store.getHighScore(GameModeId::Classic, BoardSize::Large), 9);
}

TEST(ProfileStoreTests, UnlockingAColorWorksOnceAndOnlyForRealColors)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    EXPECT_TRUE(store.unlockColor(ColorKind::Snake, kPurple));
    EXPECT_FALSE(store.unlockColor(ColorKind::Snake, kPurple));
    EXPECT_FALSE(store.unlockColor(ColorKind::Snake, 99));
    EXPECT_FALSE(store.unlockColor(ColorKind::Map, -1));
    EXPECT_THAT(store.getUnlockedColors(ColorKind::Snake), ElementsAre(0, kPurple));
}

TEST(ProfileStoreTests, OnlyAnUnlockedColorCanBeEquipped)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    EXPECT_FALSE(store.equipColor(ColorKind::Snake, kRed));
    EXPECT_EQ(store.getEquippedColor(ColorKind::Snake), static_cast<int>(SnakeColor::Blue));

    store.unlockColor(ColorKind::Snake, kRed);
    EXPECT_TRUE(store.equipColor(ColorKind::Snake, kRed));
    EXPECT_EQ(store.getEquippedColor(ColorKind::Snake), kRed);
}

TEST(ProfileStoreTests, TheSnakeAndTheMapKeepTheirOwnColors)
{
    const TempProfile profile;
    ProfileStore store(profile.path());
    store.unlockColor(ColorKind::Map, static_cast<int>(MapColor::Clay));

    EXPECT_TRUE(store.equipColor(ColorKind::Map, static_cast<int>(MapColor::Clay)));

    EXPECT_EQ(store.getEquippedColor(ColorKind::Snake), static_cast<int>(SnakeColor::Blue));
    EXPECT_EQ(store.getEquippedColor(ColorKind::Map), static_cast<int>(MapColor::Clay));
}

TEST(ProfileStoreTests, ANonexistentColorIsNeverUnlocked)
{
    const TempProfile profile;
    const ProfileStore store(profile.path());

    EXPECT_FALSE(store.isColorUnlocked(ColorKind::Snake, 99));
    EXPECT_FALSE(store.isColorUnlocked(ColorKind::Map, -1));
}

TEST(ProfileStoreTests, AnAchievementIsUnlockedOnlyOnce)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    EXPECT_FALSE(store.isAchievementUnlocked(Achievement::Win1));
    EXPECT_TRUE(store.unlockAchievement(Achievement::Win1));
    EXPECT_FALSE(store.unlockAchievement(Achievement::Win1));
    EXPECT_TRUE(store.isAchievementUnlocked(Achievement::Win1));
}

TEST(ProfileStoreTests, ANonexistentAchievementCannotBeUnlocked)
{
    const TempProfile profile;
    ProfileStore store(profile.path());

    EXPECT_FALSE(store.unlockAchievement(static_cast<Achievement>(99)));
    EXPECT_TRUE(store.getUnlockedAchievements().empty());
}
}
