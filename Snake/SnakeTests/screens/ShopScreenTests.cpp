#include "screens/ShopScreen.h"

#include "app/UiState.h"
#include "support/TestServices.h"

#include <QLabel>
#include <QPushButton>

#include <gmock/gmock.h>

#include <algorithm>
#include <iterator>
#include <utility>
#include <vector>

namespace
{
UiState stateOf(const TestServices& logic)
{
    UiState state;
    state.load(logic.services);
    return state;
}

// The colors the logic sells, cheapest first.
std::vector<SkinInfo> skinsForSale(const UiState& state)
{
    std::vector<SkinInfo> result;
    std::ranges::copy_if(state.skins, std::back_inserter(result),
                         [](const SkinInfo& skin) { return skin.source == ColorSource::Shop; });
    std::ranges::stable_sort(result, {}, &SkinInfo::price);
    return result;
}
} // namespace

TEST(ShopScreen, UnaffordableButtonsAreDisabled)
{
    TestServices logic;
    ShopScreen screen(stateOf(logic));

    const auto buttons = screen.findChildren<QPushButton*>("buyButton");
    ASSERT_FALSE(buttons.isEmpty());
    for (auto* button : buttons)
        EXPECT_FALSE(button->isEnabled());
}

TEST(ShopScreen, SellsOnlyShopColorsInAscendingPriceOrder)
{
    TestServices logic;
    logic.eatDrumsticks(200);
    const UiState state = stateOf(logic);
    ShopScreen screen(state);

    std::vector<std::pair<ColorKind, int>> requested;
    QObject::connect(&screen, &ShopScreen::purchaseRequested, &screen,
                     [&](ColorKind kind, int color) { requested.emplace_back(kind, color); });

    for (auto* button : screen.findChildren<QPushButton*>("buyButton"))
        button->click();

    std::vector<std::pair<ColorKind, int>> expected;
    for (const SkinInfo& skin : skinsForSale(state))
        expected.emplace_back(skin.kind, skin.color);
    EXPECT_THAT(requested, ::testing::ElementsAreArray(expected));
}

TEST(ShopScreen, RefreshRemovesOwnedItemsWithoutDuplicates)
{
    TestServices logic;
    ShopScreen screen(stateOf(logic));

    logic.eatDrumsticks(1000);
    for (const SkinInfo& skin : skinsForSale(stateOf(logic)))
        ASSERT_TRUE(logic.services.skins->unlockColor(skin.kind, skin.color));
    screen.refresh(stateOf(logic));
    screen.refresh(stateOf(logic));

    EXPECT_TRUE(screen.findChildren<QPushButton*>("buyButton").isEmpty());

    int messages = 0;
    for (auto* label : screen.findChildren<QLabel*>())
        messages += label->text() == "Everything is unlocked!" ? 1 : 0;
    EXPECT_EQ(messages, 1);
}
