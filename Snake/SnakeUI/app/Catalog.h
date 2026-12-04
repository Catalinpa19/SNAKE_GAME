#pragma once

#include "widgets/ArtImage.h"

#include "Types.h"

#include <QColor>
#include <QString>

#include <array>

// What exists in the game (colors, achievements, prices, rewards) comes from SnakeLogic.
// This catalog only decides how it looks.
using SnakeLogic::Achievement;
using SnakeLogic::AchievementInfo;
using SnakeLogic::BoardSize;
using SnakeLogic::ColorKind;
using SnakeLogic::ColorSource;
using SnakeLogic::GameModeId;
using SnakeLogic::GameSpeed;
using SnakeLogic::MapColor;
using SnakeLogic::SkinInfo;
using SnakeLogic::SnakeColor;

inline constexpr std::array kColorKinds{ColorKind::Snake, ColorKind::Map};

struct Palette
{
    QRgb base;  // the snake color, or the light tile of the map
    QRgb shade; // the dark tile of the map, unused for the snake
};

struct ItemInfo
{
    QString label;
    ArtSpec art;
};

namespace Catalog
{
inline constexpr std::array kFruitCounts{1, 3, 5, 10};
inline constexpr std::array kSpeeds{GameSpeed::Slow, GameSpeed::Normal, GameSpeed::Fast};
inline constexpr std::array kBoardSizes{BoardSize::Small, BoardSize::Medium, BoardSize::Large};

// Index in kFruitCounts, or -1 when the count is not offered.
int fruitCountIndex(int count);

QString modeName(GameModeId mode);
QString speedName(GameSpeed speed);
QString boardSizeName(BoardSize board);

Palette palette(ColorKind kind, int color);

ItemInfo colorInfo(const SkinInfo& skin);
ItemInfo drumstickReward(int drumsticks);
QString achievementIcon(const AchievementInfo& achievement);
} // namespace Catalog
