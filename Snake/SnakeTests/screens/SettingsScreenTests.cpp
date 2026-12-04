#include "screens/SettingsScreen.h"

#include "app/UiState.h"
#include "support/TestHelpers.h"
#include "support/TestServices.h"
#include "widgets/OptionButton.h"
#include "widgets/OptionRow.h"

#include <gmock/gmock.h>

#include <utility>
#include <vector>

namespace
{
// Rows in creation order: fruit, mode, fruit count, speed, board size, snake colors, map colors.
constexpr int kRowCount = 7;
constexpr int kFruitCountRow = 2;
constexpr int kSpeedRow = 3;
constexpr int kBoardRow = 4;
constexpr int kFirstColorRow = 5;

int enabledCells(OptionRow* row)
{
    int count = 0;
    for (auto* button : row->findChildren<QAbstractButton*>())
        count += dynamic_cast<OptionButton*>(button) && button->isEnabled() ? 1 : 0;
    return count;
}

UiState stateOf(const TestServices& logic)
{
    UiState state;
    state.load(logic.services);
    return state;
}

class FruitCountTest : public ::testing::TestWithParam<int>
{
};

class SpeedAndBoardTest : public ::testing::TestWithParam<int>
{
};
} // namespace

TEST_P(FruitCountTest, SignalUsesTheCatalogValue)
{
    TestServices logic;
    SettingsScreen screen(stateOf(logic));
    const auto rows = screen.findChildren<OptionRow*>();
    ASSERT_EQ(rows.size(), kRowCount);

    std::vector<int> counts;
    QObject::connect(&screen, &SettingsScreen::fruitCountSelected, &screen, [&](int count) { counts.push_back(count); });

    rows[kFruitCountRow]->select(GetParam());

    EXPECT_THAT(counts, ::testing::ElementsAre(Catalog::kFruitCounts[GetParam()]));
}

INSTANTIATE_TEST_SUITE_P(Counts, FruitCountTest, ::testing::Values(0, 1, 2, 3));

TEST_P(SpeedAndBoardTest, SignalsUseTheLogicValues)
{
    TestServices logic;
    SettingsScreen screen(stateOf(logic));
    const auto rows = screen.findChildren<OptionRow*>();

    std::vector<GameSpeed> speeds;
    std::vector<BoardSize> boards;
    QObject::connect(&screen, &SettingsScreen::speedSelected, &screen, [&](GameSpeed speed) { speeds.push_back(speed); });
    QObject::connect(&screen, &SettingsScreen::boardSizeSelected, &screen, [&](BoardSize board) { boards.push_back(board); });

    rows[kSpeedRow]->select(GetParam());
    rows[kBoardRow]->select(GetParam());

    EXPECT_THAT(speeds, ::testing::ElementsAre(Catalog::kSpeeds[GetParam()]));
    EXPECT_THAT(boards, ::testing::ElementsAre(Catalog::kBoardSizes[GetParam()]));
}

INSTANTIATE_TEST_SUITE_P(Choices, SpeedAndBoardTest, ::testing::Values(0, 1, 2));

TEST(SettingsScreen, BackEmitsTheRequest)
{
    TestServices logic;
    SettingsScreen screen(stateOf(logic));
    int requests = 0;
    QObject::connect(&screen, &PanelScreen::backRequested, &screen, [&] { ++requests; });

    auto* back = findButton(screen, "Back");
    ASSERT_NE(back, nullptr);
    back->click();

    EXPECT_EQ(requests, 1);
}

TEST(SettingsScreen, OnlyFreeColorsAreSelectableAtFirst)
{
    TestServices logic;
    SettingsScreen screen(stateOf(logic));
    const auto rows = screen.findChildren<OptionRow*>();

    for (const ColorKind kind : kColorKinds)
        EXPECT_EQ(enabledCells(rows[kFirstColorRow + static_cast<int>(kind)]), 1);
}

TEST(SettingsScreen, RefreshUnlocksColorsAndSelectionEmitsTheColor)
{
    TestServices logic;
    SettingsScreen screen(stateOf(logic));
    const auto rows = screen.findChildren<OptionRow*>();

    std::vector<std::pair<ColorKind, int>> selected;
    QObject::connect(&screen, &SettingsScreen::colorSelected, &screen,
                     [&](ColorKind kind, int color) { selected.emplace_back(kind, color); });

    logic.eatDrumsticks(50);
    ASSERT_TRUE(logic.services.skins->unlockColor(ColorKind::Snake, static_cast<int>(SnakeColor::Purple)));
    screen.refresh(stateOf(logic));
    rows[kFirstColorRow]->select(static_cast<int>(SnakeColor::Purple));

    EXPECT_THAT(selected, ::testing::ElementsAre(std::make_pair(ColorKind::Snake, static_cast<int>(SnakeColor::Purple))));
}
