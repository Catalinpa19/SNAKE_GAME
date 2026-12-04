#include "screens/AchievementsScreen.h"

#include "app/Catalog.h"
#include "app/NumberFormat.h"
#include "app/UiState.h"
#include "widgets/ListRow.h"

namespace
{
constexpr QSize kHeaderArtSize(32, 42);
constexpr QSize kIconSize(48, 60);
constexpr QSize kRewardArtSize(24, 24);
} // namespace

AchievementsScreen::AchievementsScreen(const UiState& state, QWidget* parent)
    : ListScreen(QStringLiteral("trophy"), kHeaderArtSize, parent)
{
    refresh(state);
}

void AchievementsScreen::refresh(const UiState& state)
{
    clearRows();

    int unlockedCount = 0;
    for (const AchievementInfo& achievement : state.achievements)
    {
        unlockedCount += achievement.unlocked ? 1 : 0;
        addRow(createRow(achievement, state, !achievement.unlocked));
    }
    endRows();

    setHeaderText(QStringLiteral("%1 / %2").arg(formatCount(unlockedCount), formatCount(state.achievements.size())));
}

ListRow* AchievementsScreen::createRow(const AchievementInfo& achievement, const UiState& state, bool dimmed)
{
    const ItemInfo reward = achievement.rewardColor < 0
                                ? Catalog::drumstickReward(achievement.rewardDrumsticks)
                                : Catalog::colorInfo(state.skin(achievement.rewardKind, achievement.rewardColor));
    auto* row = new ListRow(ArtSpec(Catalog::achievementIcon(achievement)), kIconSize, dimmed);
    row->addTitle(QString::fromStdString(achievement.name));
    row->addText(QString::fromStdString(achievement.description));
    row->addArtLine(tr("Unlocks:"), reward.art, kRewardArtSize, reward.label);
    return row;
}
