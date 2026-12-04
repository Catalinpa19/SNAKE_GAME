#pragma once

#include "app/Catalog.h"
#include "screens/PanelScreen.h"

#include <QList>

#include <functional>

struct UiState;
class OptionRow;
struct OptionSpec;

class SettingsScreen : public PanelScreen
{
    Q_OBJECT

public:
    explicit SettingsScreen(const UiState& state, QWidget* parent = nullptr);

    // Re-reads which colors are unlocked.
    void refresh(const UiState& state);

signals:
    void fruitCountSelected(int count);
    void speedSelected(GameSpeed speed);
    void boardSizeSelected(BoardSize board);
    void colorSelected(ColorKind kind, int color);

private:
    OptionRow* addPickRow(const QList<OptionSpec>& options, int artBox, int selected,
                          const std::function<void(int)>& pick);
    OptionRow* addColorRow(ColorKind kind, const UiState& state);

    std::array<OptionRow*, kColorKinds.size()> m_colorRows{};
    QList<OptionRow*> m_randomizableRows;
};
