#include "app/MainWindow.h"

#include "screens/MainMenuScreen.h"
#include "screens/PauseOverlay.h"
#include "screens/SettingsScreen.h"
#include "screens/ShopScreen.h"
#include "support/TestHelpers.h"
#include "support/TestServices.h"

#include <QLabel>
#include <QPushButton>

#include <gtest/gtest.h>

using SnakeLogic::ColorKind;
using SnakeLogic::SnakeColor;

namespace
{
constexpr int kPurple = static_cast<int>(SnakeColor::Purple); // the cheapest snake color of the shop
}

TEST(MainWindow, BuyingInTheShopGoesThroughTheSkinService)
{
    TestServices logic;
    logic.eatDrumsticks(50);
    MainWindow window(logic.services);
    auto* shop = window.findChild<ShopScreen*>();
    ASSERT_NE(shop, nullptr);
    const int before = shop->findChildren<QPushButton*>("buyButton").size();

    emit shop->purchaseRequested(ColorKind::Snake, kPurple);

    EXPECT_EQ(logic.services.progress->getApplesBalance(), 0);
    EXPECT_EQ(shop->findChildren<QPushButton*>("buyButton").size(), before - 1);
}

TEST(MainWindow, ClickingBuyUnlocksTheColor)
{
    TestServices logic;
    logic.eatDrumsticks(40); // enough only for the cheapest color of the shop
    MainWindow window(logic.services);
    auto* shop = window.findChild<ShopScreen*>();

    for (auto* button : shop->findChildren<QPushButton*>("buyButton"))
    {
        if (button->isEnabled())
        {
            button->click();
            break;
        }
    }

    EXPECT_EQ(logic.services.progress->getApplesBalance(), 0);
}

TEST(MainWindow, ThePickedColorIsSavedByTheLogic)
{
    TestServices logic;
    logic.eatDrumsticks(50);
    ASSERT_TRUE(logic.services.skins->unlockColor(ColorKind::Snake, kPurple));
    MainWindow window(logic.services);

    emit window.findChild<SettingsScreen*>()->colorSelected(ColorKind::Snake, kPurple);

    EXPECT_EQ(logic.load().skins->getEquippedColor(ColorKind::Snake), kPurple);
}

TEST(MainWindow, PlayCreatesARoundAndLeavingDropsIt)
{
    TestServices logic;
    MainWindow window(logic.services);
    EXPECT_EQ(window.round(), nullptr);

    findButton(*window.findChild<MainMenuScreen*>(), "Play")->click();
    ASSERT_NE(window.round(), nullptr);
    EXPECT_EQ(window.round()->getState(), SnakeLogic::GameState::Ready);

    findButton(*window.findChild<PauseOverlay*>(), "Leave game")->click();
    EXPECT_EQ(window.round(), nullptr);
}
