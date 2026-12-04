#include "widgets/OptionButton.h"

#include "app/Theme.h"
#include "widgets/Drawing.h"

#include <QPainter>

namespace
{
constexpr int kCornerRadius = 6;
constexpr int kLockSize = 20;
constexpr qreal kIdleOpacity = 0.55;
} // namespace

OptionButton::OptionButton(const ArtSpec& art, const QSize& cellSize, int artBox, QWidget* parent)
    : QAbstractButton(parent)
    , m_art(art)
    , m_cellSize(cellSize)
    , m_artBox(artBox)
{
    setCheckable(true);
    setAttribute(Qt::WA_Hover);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::TabFocus);
    setFixedSize(cellSize);
}

QSize OptionButton::sizeHint() const
{
    return m_cellSize;
}

void OptionButton::setLocked(bool locked)
{
    m_locked = locked;
    setEnabled(!locked);
    setCursor(locked ? Qt::ArrowCursor : Qt::PointingHandCursor);
    update();
}

void OptionButton::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const QRectF frame = QRectF(rect()).adjusted(1, 1, -1, -1);
    if (isChecked())
    {
        painter.setPen(QPen(Theme::GroundLight, 2));
        painter.setBrush(Theme::Selection);
        painter.drawRoundedRect(frame, kCornerRadius, kCornerRadius);
    }
    else if (underMouse() && !m_locked)
    {
        painter.setPen(Qt::NoPen);
        painter.setBrush(Theme::Hover);
        painter.drawRoundedRect(frame, kCornerRadius, kCornerRadius);
    }

    if (m_locked)
        painter.setOpacity(Theme::DimmedOpacity);
    else
        painter.setOpacity(isChecked() || underMouse() ? 1.0 : kIdleOpacity);

    m_art.paint(painter, centeredSquare(QRectF(rect()).center(), m_artBox));

    if (m_locked)
    {
        painter.setOpacity(1.0);
        m_lockIcon.render(&painter, centeredSquare(QRectF(rect()).center(), kLockSize));
    }
}
