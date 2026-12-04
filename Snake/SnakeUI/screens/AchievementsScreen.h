#pragma once

#include "app/Catalog.h"
#include "screens/ListScreen.h"

class ListRow;
struct UiState;

class AchievementsScreen : public ListScreen
{
public:
    explicit AchievementsScreen(const UiState& state, QWidget* parent = nullptr);

    void refresh(const UiState& state);

    // The row that presents an achievement and its reward, also used by the unlock notification.
    static ListRow* createRow(const AchievementInfo& achievement, const UiState& state, bool dimmed);
};
