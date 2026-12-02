#pragma once

#include "Types.h"

#include <vector>

namespace SnakeLogic
{
    class ISkinService
    {
    public:
        virtual ~ISkinService() = default;

        virtual std::vector<SkinInfo> getAvailableSkins() const = 0;
        virtual int getEquippedColor(ColorKind kind) const = 0;
        virtual bool unlockColor(ColorKind kind, int color) = 0;
        virtual bool equipColor(ColorKind kind, int color) = 0;
    };
}