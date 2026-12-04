#include "screens/ShopScreen.h"

#include "app/NumberFormat.h"
#include "app/UiState.h"
#include "widgets/ListRow.h"

#include <QLabel>
#include <QPushButton>

#include <algorithm>
#include <iterator>
#include <vector>

namespace
{
constexpr QSize kHeaderArtSize(32, 32);
constexpr QSize kSwatchSize(48, 48);
constexpr QSize kPriceArtSize(16, 16);
constexpr QSize kBuyButtonSize(76, 36);

std::vector<SkinInfo> colorsForSale(const UiState& state)
{
    std::vector<SkinInfo> result;
    std::ranges::copy_if(state.skins, std::back_inserter(result),
                         [](const SkinInfo& skin) { return skin.source == ColorSource::Shop && !skin.unlocked; });
    std::ranges::stable_sort(result, {}, &SkinInfo::price);
    return result;
}
} // namespace

ShopScreen::ShopScreen(const UiState& state, QWidget* parent)
    : ListScreen(QStringLiteral("drumstick"), kHeaderArtSize, parent)
{
    refresh(state);
}

void ShopScreen::refresh(const UiState& state)
{
    clearRows();
    setHeaderText(formatCount(state.applesBalance));

    const std::vector<SkinInfo> items = colorsForSale(state);
    if (items.empty())
    {
        auto* message = new QLabel(tr("Everything is unlocked!"), rowsParent());
        message->setObjectName(QStringLiteral("panelText"));
        message->setAlignment(Qt::AlignCenter);
        addRow(message);
    }

    for (const SkinInfo& skin : items)
    {
        const bool affordable = state.applesBalance >= skin.price;
        const ItemInfo info = Catalog::colorInfo(skin);

        auto* row = new ListRow(info.art, kSwatchSize, !affordable);
        row->addTitle(info.label);
        row->addArtLine({}, QStringLiteral("drumstick"), kPriceArtSize, formatCount(skin.price));

        auto* buy = new QPushButton(tr("Buy"), row);
        buy->setObjectName(QStringLiteral("buyButton"));
        buy->setFixedSize(kBuyButtonSize);
        buy->setCursor(Qt::PointingHandCursor);
        buy->setEnabled(affordable);
        connect(buy, &QPushButton::clicked, this,
                [this, kind = skin.kind, color = skin.color] { emit purchaseRequested(kind, color); });
        row->setAction(buy);

        addRow(row);
    }
    endRows();
}
