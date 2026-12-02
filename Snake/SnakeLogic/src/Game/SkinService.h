#pragma once

#include "../../api/ISkinService.h"
#include "../../api/ProfileStore.h"
#include "../../api/IProgressService.h"

#include <memory>

namespace SnakeLogic
{
    class SkinService final : public ISkinService
    {
    private:
        std::shared_ptr<ProfileStore> profile;
        std::shared_ptr<IProgressService> progress;

    public:
        SkinService(
            std::shared_ptr<ProfileStore> profileStore,
            std::shared_ptr<IProgressService> progressService
        );

        std::vector<SkinInfo> getAvailableSkins() const override;
        int getEquippedColor(ColorKind kind) const override;
        bool unlockColor(ColorKind kind, int color) override;
        bool equipColor(ColorKind kind, int color) override;
    };
}