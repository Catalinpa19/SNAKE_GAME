#include "app/Catalog.h"

#include "app/NumberFormat.h"

#include <QCoreApplication>

#include <algorithm>

namespace
{
// Indexed by the value of SnakeColor.
constexpr std::array kSnakePalettes{
    Palette{0x4E7CF6, 0}, // Blue
    Palette{0x5BC8F5, 0}, // LightBlue
    Palette{0x7B4FC9, 0}, // Purple
    Palette{0xE86AA8, 0}, // Pink
    Palette{0xE7471D, 0}, // Red
    Palette{0xF5A623, 0}, // Orange
    Palette{0xF7D23E, 0}, // Yellow
    Palette{0x58A828, 0}, // Green
    Palette{0x3A3A44, 0}, // Black
    Palette{0xF2F2F2, 0}, // White
};

// Indexed by the value of MapColor.
constexpr std::array kMapPalettes{
    Palette{0xC9A25F, 0xB98F4C}, // Sand
    Palette{0xB5654A, 0xA5553B}, // Clay
    Palette{0xC27C45, 0xB06E3B}, // Copper
    Palette{0x8E3A4A, 0x7A2E3C}, // Burgundy
    Palette{0x8F7390, 0x7E6380}, // Mauve
    Palette{0x4B5573, 0x3D4663}, // Night
    Palette{0x6F8190, 0x5F717F}, // Slate
    Palette{0xA8A8A8, 0x969696}, // Ash
    Palette{0x6A635C, 0x5E5751}, // Charcoal
    Palette{0xD9CBA8, 0xC9BB98}, // Bone
};

static_assert(kSnakePalettes.size() == static_cast<size_t>(SnakeColor::White) + 1);
static_assert(kMapPalettes.size() == static_cast<size_t>(MapColor::Bone) + 1);

QString text(const char* source)
{
    return QCoreApplication::translate("Catalog", source);
}

ArtSpec colorArt(ColorKind kind, const Palette& palette)
{
    if (kind == ColorKind::Map)
    {
        return {QStringLiteral("size_3x3"),
                {{QStringLiteral("#C9A25F"), QColor(palette.base).name()},
                 {QStringLiteral("#B98F4C"), QColor(palette.shade).name()}}};
    }

    const QColor base(palette.base);
    return {QStringLiteral("sphere"),
            {{QStringLiteral("#4E7CF6"), base.name()},
             {QStringLiteral("#2B3FA8"), base.darker(160).name()},
             {QStringLiteral("#8FB0FF"), base.lighter(150).name()}}};
}
} // namespace

namespace Catalog
{
int fruitCountIndex(int count)
{
    const auto it = std::ranges::find(kFruitCounts, count);
    return it == kFruitCounts.end() ? -1 : static_cast<int>(it - kFruitCounts.begin());
}

QString modeName(GameModeId mode)
{
    switch (mode)
    {
    case GameModeId::Classic:
        return text("Classic");
    }
    return {};
}

QString speedName(GameSpeed speed)
{
    switch (speed)
    {
    case GameSpeed::Slow:
        return text("Slow");
    case GameSpeed::Normal:
        return text("Normal");
    case GameSpeed::Fast:
        return text("Fast");
    }
    return {};
}

QString boardSizeName(BoardSize board)
{
    switch (board)
    {
    case BoardSize::Small:
        return text("Small");
    case BoardSize::Medium:
        return text("Medium");
    case BoardSize::Large:
        return text("Large");
    }
    return {};
}

Palette palette(ColorKind kind, int color)
{
    const auto index = static_cast<size_t>(color);
    return kind == ColorKind::Snake ? kSnakePalettes.at(index) : kMapPalettes.at(index);
}

ItemInfo colorInfo(const SkinInfo& skin)
{
    const QString pattern = skin.kind == ColorKind::Snake ? text("%1 snake") : text("%1 map");
    return {pattern.arg(QString::fromStdString(skin.name)), colorArt(skin.kind, palette(skin.kind, skin.color))};
}

ItemInfo drumstickReward(int drumsticks)
{
    return {text("+%1 drumsticks").arg(formatCount(drumsticks)), QStringLiteral("drumstick")};
}

QString achievementIcon(const AchievementInfo& achievement)
{
    // Achievements that pay drumsticks are the winning ones.
    return achievement.rewardColor < 0 ? QStringLiteral("trophy") : QStringLiteral("achievements");
}
} // namespace Catalog
