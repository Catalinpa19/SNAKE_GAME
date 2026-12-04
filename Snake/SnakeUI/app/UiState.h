#pragma once

#include "app/Catalog.h"

#include "IAchievementService.h"
#include "IProgressService.h"
#include "ISkinService.h"

#include <algorithm>
#include <iterator>
#include <vector>

// What the screens show. The settings are what the player picked for the next round; everything else is
// a copy of what SnakeLogic holds, taken with load().
struct UiState
{
    SnakeLogic::GameSettings settings;

    int applesBalance = 0;
    int bestScore = 0;
    std::vector<SkinInfo> skins;
    std::vector<AchievementInfo> achievements;

    void load(const SnakeLogic::Services& services)
    {
        applesBalance = services.progress->getApplesBalance();
        bestScore = services.progress->getHighScore(settings.mode, settings.board);
        skins = services.skins->getAvailableSkins();
        achievements = services.achievements->getAchievements();
    }

    // The colors of one kind, in the order SnakeLogic lists them.
    std::vector<SkinInfo> colors(ColorKind kind) const
    {
        std::vector<SkinInfo> result;
        std::ranges::copy_if(skins, std::back_inserter(result), [kind](const SkinInfo& skin) { return skin.kind == kind; });
        return result;
    }

    const SkinInfo& skin(ColorKind kind, int color) const
    {
        return *std::ranges::find_if(skins, [=](const SkinInfo& item) { return item.kind == kind && item.color == color; });
    }

    int equipped(ColorKind kind) const
    {
        return std::ranges::find_if(skins, [kind](const SkinInfo& item) { return item.kind == kind && item.equipped; })->color;
    }
};
