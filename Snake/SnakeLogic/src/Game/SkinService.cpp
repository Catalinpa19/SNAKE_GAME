#include "SkinService.h"

#include <array>
#include <stdexcept>
#include <utility>

namespace SnakeLogic
{
    namespace
    {
        struct ColorDefinition
        {
            ColorKind kind;
            int color;
            const char* name;
            ColorSource source;
            int price;
        };

        constexpr std::array<ColorDefinition, 20> colorDefinitions{ {
            {ColorKind::Snake, 0, "Blue", ColorSource::Default, 0},
            {ColorKind::Snake, 1, "Light blue", ColorSource::Achievement, 0},
            {ColorKind::Snake, 2, "Purple", ColorSource::Shop, 50},
            {ColorKind::Snake, 3, "Pink", ColorSource::Shop, 60},
            {ColorKind::Snake, 4, "Red", ColorSource::Achievement, 0},
            {ColorKind::Snake, 5, "Orange", ColorSource::Achievement, 0},
            {ColorKind::Snake, 6, "Yellow", ColorSource::Achievement, 0},
            {ColorKind::Snake, 7, "Green", ColorSource::Shop, 80},
            {ColorKind::Snake, 8, "Black", ColorSource::Achievement, 0},
            {ColorKind::Snake, 9, "White", ColorSource::Shop, 150},
            {ColorKind::Map, 0, "Sand", ColorSource::Default, 0},
            {ColorKind::Map, 1, "Clay", ColorSource::Achievement, 0},
            {ColorKind::Map, 2, "Copper", ColorSource::Shop, 40},
            {ColorKind::Map, 3, "Burgundy", ColorSource::Achievement, 0},
            {ColorKind::Map, 4, "Mauve", ColorSource::Shop, 60},
            {ColorKind::Map, 5, "Night", ColorSource::Achievement, 0},
            {ColorKind::Map, 6, "Slate", ColorSource::Shop, 70},
            {ColorKind::Map, 7, "Ash", ColorSource::Achievement, 0},
            {ColorKind::Map, 8, "Charcoal", ColorSource::Achievement, 0},
            {ColorKind::Map, 9, "Bone", ColorSource::Shop, 100}
        } };

        const ColorDefinition* findDefinition(ColorKind kind, int color)
        {
            for (const auto& definition : colorDefinitions)
            {
                if (definition.kind == kind && definition.color == color)
                {
                    return &definition;
                }
            }

            return nullptr;
        }
    }

    SkinService::SkinService(
        std::shared_ptr<ProfileStore> profileStore,
        std::shared_ptr<IProgressService> progressService
    )
        : profile(std::move(profileStore)),
        progress(std::move(progressService))
    {
        if (!profile || !progress)
        {
            throw std::invalid_argument("Skin service dependencies cannot be null");
        }
    }

    std::vector<SkinInfo> SkinService::getAvailableSkins() const
    {
        std::vector<SkinInfo> result;
        result.reserve(colorDefinitions.size());

        for (const auto& definition : colorDefinitions)
        {
            result.push_back({
                definition.kind,
                definition.color,
                definition.name,
                definition.source,
                definition.price,
                profile->isColorUnlocked(definition.kind, definition.color),
                profile->getEquippedColor(definition.kind) == definition.color
                });
        }

        return result;
    }

    int SkinService::getEquippedColor(ColorKind kind) const
    {
        return profile->getEquippedColor(kind);
    }

    bool SkinService::unlockColor(ColorKind kind, int color)
    {
        const auto* definition = findDefinition(kind, color);

        if (definition == nullptr)
        {
            return false;
        }

        if (profile->isColorUnlocked(kind, color))
        {
            return true;
        }

        if (definition->source == ColorSource::Achievement)
        {
            return false;
        }

        if (definition->source == ColorSource::Default)
        {
            return profile->unlockColor(kind, color);
        }

        if (!progress->trySpendApples(definition->price))
        {
            return false;
        }

        return profile->unlockColor(kind, color);
    }

    bool SkinService::equipColor(ColorKind kind, int color)
    {
        if (findDefinition(kind, color) == nullptr)
        {
            return false;
        }

        return profile->equipColor(kind, color);
    }
}