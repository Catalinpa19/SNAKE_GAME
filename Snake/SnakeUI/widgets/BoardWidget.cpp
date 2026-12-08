#include "widgets/BoardWidget.h"

#include "app/Theme.h"
#include "widgets/Drawing.h"
#include "widgets/GuideWidget.h"

#include <QLineF>
#include <QPainter>
#include <QPainterPath>
#include <QRegion>
#include <QResizeEvent>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace
{
constexpr int kPreferredCell = 30;
constexpr int kCornerRadius = 6;
constexpr int kGuideTop = 64;
const QColor kDefaultSnake(0x4E, 0x7C, 0xF6);
constexpr qreal kShadowOpacity = 0.11;
constexpr int kTailDarkening = 16;  // percent, how much darker the tail is than the head
constexpr qreal kShadeStep = 0.25;  // length of one shade of the body, in cells
constexpr qreal kBiteEnd = 0.6;     // part of a step after which the eaten drumstick is gone
constexpr qreal kPulsePeak = 1.2;   // size of a drumstick at the top of its pulse, in cells
constexpr int kPulseMs = 900;       // one pulse, from the size of a cell to the peak and back
constexpr size_t kDigestSteps = 4;  // steps until a swallowed drumstick is digested
constexpr qreal kBulge = 0.4;       // how much wider than the body a fresh bite makes it
constexpr qreal kGulp = 0.15;       // how much the head grows on a bite
const QSizeF kHeadArt(54, 43);      // size of the head art, in its own pixels
constexpr qreal kHeadArtBody = 35;  // how many of them match the thickness of the body

// The outline of the head art in black. The details lie on top of the outline, so they are hidden: drawn
// too, they would make darker spots in the half-transparent shadow.
ArtReplacements shadowColors()
{
    ArtReplacements colors{{QStringLiteral("#4E7CF6"), QStringLiteral("#000000")}};
    for (const char* detail : {"#15449E", "#FFFFFF", "#FFDA5A", "#FBB900", "#E7471D", "#B5331A", "#F26B3A", "#1B1B33"})
        colors.append({QLatin1StringView(detail), QStringLiteral("none")});
    return colors;
}

// The deeper tone of the snake color, for the mouth and the nostrils.
QColor deepTone(const QColor& color)
{
    return QColor::fromHsvF(color.hsvHueF(), std::min(1.0f, color.hsvSaturationF() * 1.28f), color.valueF() * 0.64f);
}

// The drumstick without the empty border of its art, so it fills the cell.
const ArtSpec kBoardDrumstick(QStringLiteral("drumstick"),
                              {{QStringLiteral("viewBox=\"0 0 16 16\""), QStringLiteral("viewBox=\"1 2 12 12\"")}});

QPoint offset(const SnakeLogic::Position& from, const SnakeLogic::Position& to)
{
    return {to.column - from.column, to.row - from.row};
}

QPointF place(const SnakeLogic::Position& position)
{
    return QPointF(position.column, position.row);
}

QPointF between(const QPointF& from, const QPointF& to, qreal part)
{
    return from + (to - from) * part;
}

// The rectangle covered by a square of the given side sliding from one point to another.
QRectF stroke(const QPointF& from, const QPointF& to, qreal side)
{
    return QRectF(from, to).normalized().adjusted(-side / 2, -side / 2, side / 2, side / 2);
}
} // namespace

BoardWidget::HeadArt::HeadArt(const QString& name)
    : art(name)
    , shadow({name, shadowColors()})
{
}

BoardWidget::BoardWidget(QWidget* parent)
    : QWidget(parent)
    , m_light(Theme::GroundLight)
    , m_dark(Theme::GroundDark)
    , m_drumstick(kBoardDrumstick)
    , m_closedHead(QStringLiteral("snake_head"))
    , m_openHead(QStringLiteral("snake_head_open"))
    , m_deadHead(QStringLiteral("snake_head_dead"))
    , m_guide(new GuideWidget(this))
    , m_overlay(new QVBoxLayout(this))
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setSnakeColor(kDefaultSnake);

    m_step.setStartValue(0.0);
    m_step.setEndValue(1.0);
    connect(&m_step, &QVariantAnimation::valueChanged, this, [this](const QVariant& value) {
        m_progress = value.toReal();
        update();
    });

    m_pulse.setDuration(kPulseMs);
    m_pulse.setStartValue(1.0);
    m_pulse.setKeyValueAt(0.5, kPulsePeak);
    m_pulse.setEndValue(1.0);
    m_pulse.setEasingCurve(QEasingCurve::InOutSine);
    m_pulse.setLoopCount(-1);
    connect(&m_pulse, &QVariantAnimation::valueChanged, this, [this](const QVariant& size) {
        m_drumstickSize = size.toReal();
        update();
    });

    m_overlay->addSpacing(kGuideTop);
    m_overlay->addWidget(m_guide, 0, Qt::AlignHCenter);
    m_overlay->addStretch();
}

QSize BoardWidget::sizeHint() const
{
    return m_grid * kPreferredCell;
}

QSize BoardWidget::minimumSizeHint() const
{
    return m_grid * kMinimumCell;
}

void BoardWidget::setGridSize(const QSize& grid)
{
    m_step.stop();
    m_progress = 1.0;
    m_grid = grid;
    m_snapshot = {};
    m_swallowed.clear();
    m_bitten.reset();
    m_dead = false;
    m_turnedHead.reset();
    updateGeometry();
    updateOverlay();
    update();
}

void BoardWidget::showSnapshot(const SnakeLogic::GameSnapshot& snapshot, int stepMs)
{
    const bool moved = !m_snapshot.snakeBody.empty() && !snapshot.snakeBody.empty() &&
                       !(m_snapshot.snakeBody.front() == snapshot.snakeBody.front());
    const bool ate = snapshot.score > m_snapshot.score;

    m_bitten.reset();
    m_turnedHead.reset();
    if (moved)
    {
        m_previousTail = m_snapshot.snakeBody.back();
        for (size_t& index : m_swallowed)
            ++index;
        std::erase_if(m_swallowed,
                      [&](size_t index) { return index >= std::min(kDigestSteps, snapshot.snakeBody.size()); });
        if (ate)
            m_bitten = snapshot.snakeBody.front();
    }
    if (ate)
        m_swallowed.push_back(0);
    // A round that ends without the snake moving ended in a wall or in its own body.
    m_dead = !moved && snapshot.state == SnakeLogic::GameState::GameOver;
    m_snapshot = snapshot;

    m_step.stop();
    m_progress = 1.0;
    if (moved && stepMs > 0)
    {
        m_progress = 0.0;
        m_step.setDuration(stepMs);
        m_step.start();
    }
    update();
}

void BoardWidget::turnHead(SnakeLogic::Direction direction)
{
    using SnakeLogic::Direction;
    switch (direction)
    {
    case Direction::Up:
        m_turnedHead = QPoint(0, -1);
        break;
    case Direction::Down:
        m_turnedHead = QPoint(0, 1);
        break;
    case Direction::Left:
        m_turnedHead = QPoint(-1, 0);
        break;
    case Direction::Right:
        m_turnedHead = QPoint(1, 0);
        break;
    }
    update();
}

void BoardWidget::setGroundColors(const QColor& light, const QColor& dark)
{
    m_light = light;
    m_dark = dark;
    update();
}

void BoardWidget::setSnakeColor(const QColor& color)
{
    m_snake = color;
    const ArtReplacements colors{{QStringLiteral("#4E7CF6"), color.name()},
                                 {QStringLiteral("#15449E"), deepTone(color).name()}};
    for (HeadArt* head : {&m_closedHead, &m_openHead, &m_deadHead})
        head->art.setReplacements(colors);
    update();
}

void BoardWidget::setGuideVisible(bool visible)
{
    m_guide->setVisible(visible);
}

QRect BoardWidget::boardRect() const
{
    const int cell = std::max(1, std::min(width() / m_grid.width(), height() / m_grid.height()));
    QRect board(QPoint(), m_grid * cell);
    board.moveCenter(rect().center());
    return board;
}

int BoardWidget::cellSize() const
{
    return boardRect().width() / m_grid.width();
}

QPointF BoardWidget::center(const QPointF& at) const
{
    return QPointF(boardRect().topLeft()) + (at + QPointF(0.5, 0.5)) * cellSize();
}

std::vector<QPointF> BoardWidget::spine() const
{
    const auto& body = m_snapshot.snakeBody;
    std::vector<QPointF> line;
    line.reserve(body.size() + 1);

    // The head is on its way from the neck to its cell, the tail from where it was to the last cell.
    line.push_back(center(body.size() > 1 ? between(place(body[1]), place(body[0]), m_progress) : place(body[0])));
    for (size_t i = 1; i < body.size(); ++i)
        line.push_back(center(place(body[i])));
    if (m_progress < 1.0 && !(m_previousTail == body.back()))
        line.push_back(center(between(place(m_previousTail), place(body.back()), m_progress)));
    return line;
}

void BoardWidget::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    updateOverlay();
}

void BoardWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    m_pulse.start();
}

void BoardWidget::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    m_pulse.stop();
}

void BoardWidget::updateOverlay()
{
    const QRect board = boardRect();
    m_overlay->setContentsMargins(board.left(), board.top(), width() - board.right() - 1, height() - board.bottom() - 1);
}

void BoardWidget::paintEvent(QPaintEvent*)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    QPainterPath clip;
    clip.addRoundedRect(boardRect(), kCornerRadius, kCornerRadius);
    painter.setClipPath(clip);

    drawGround(painter);
    drawDrumsticks(painter);
    // The snake is made of sharp blocks, like the rest of the pixel art.
    painter.setRenderHint(QPainter::Antialiasing, false);
    drawSnake(painter);
}

void BoardWidget::drawGround(QPainter& painter) const
{
    drawCheckerboard(painter, boardRect().topLeft(), m_grid, cellSize(), m_light, m_dark);
}

void BoardWidget::drawDrumsticks(QPainter& painter)
{
    for (const SnakeLogic::Position& apple : m_snapshot.apples)
        drawDrumstick(painter, apple);
    if (stillBiting())
        drawDrumstick(painter, *m_bitten);
}

void BoardWidget::drawDrumstick(QPainter& painter, const SnakeLogic::Position& position)
{
    m_drumstick.paint(painter, centeredSquare(center(place(position)), cellSize() * m_drumstickSize), ArtScale::Fill);
}

// The snake looks away from its neck, unless it was turned when it crashed.
QPoint BoardWidget::heading() const
{
    if (m_turnedHead)
        return *m_turnedHead;
    const auto& body = m_snapshot.snakeBody;
    return body.size() < 2 ? QPoint(1, 0) : offset(body[1], body[0]);
}

bool BoardWidget::drumstickAhead() const
{
    const QPoint forward = heading();
    return std::ranges::any_of(m_snapshot.apples, [&](const SnakeLogic::Position& apple) {
        const QPoint to = offset(m_snapshot.snakeBody.front(), apple);
        const int distance = QPoint::dotProduct(to, forward);
        const int aside = std::abs(to.x() * forward.y() - to.y() * forward.x());
        return distance >= 1 && distance <= 2 && aside <= 1;
    });
}

bool BoardWidget::stillBiting() const
{
    return m_bitten && m_progress < kBiteEnd;
}

BoardWidget::HeadArt& BoardWidget::headLook()
{
    if (m_dead)
        return m_deadHead;
    return stillBiting() || drumstickAhead() ? m_openHead : m_closedHead;
}

void BoardWidget::drawSnake(QPainter& painter)
{
    if (m_snapshot.snakeBody.empty())
        return;

    const std::vector<QPointF> line = spine();
    HeadArt& head = headLook();
    const qreal depth = std::max(1.0, cellSize() / 7.0);

    // One shadow for the whole snake, a little below it.
    QRegion shadow;
    for (size_t i = 1; i < line.size(); ++i)
        shadow += stroke(line[i - 1], line[i], cellSize()).toAlignedRect();
    painter.save();
    painter.setOpacity(kShadowOpacity);
    painter.setClipRegion(shadow.translated(0, qRound(depth)), Qt::IntersectClip);
    painter.fillRect(rect(), Qt::black);
    painter.restore();
    painter.save();
    painter.setOpacity(kShadowOpacity);
    drawHead(painter, head.shadow, line, depth);
    painter.restore();

    drawBody(painter, line);
    drawHead(painter, head.art, line, 0);
}

void BoardWidget::drawBody(QPainter& painter, const std::vector<QPointF>& line) const
{
    const qreal cell = cellSize();
    const qreal total = static_cast<qreal>(std::max<size_t>(1, m_snapshot.snakeBody.size() - 1));
    const auto shade = [&](qreal cellsFromHead) {
        return m_snake.darker(100 + static_cast<int>(kTailDarkening * std::min(1.0, cellsFromHead / total)));
    };

    // Short pieces from the tail to the head, each a bit lighter than the one behind it.
    qreal distance = 0;
    for (size_t i = 1; i < line.size(); ++i)
        distance += QLineF(line[i - 1], line[i]).length() / cell;
    for (size_t i = line.size() - 1; i > 0; --i)
    {
        const qreal length = QLineF(line[i - 1], line[i]).length() / cell;
        distance -= length;
        const int pieces = std::max(1, static_cast<int>(std::ceil(length / kShadeStep)));
        for (int piece = pieces; piece > 0; --piece)
        {
            const QPointF near = between(line[i - 1], line[i], static_cast<qreal>(piece - 1) / pieces);
            const QPointF far = between(line[i - 1], line[i], static_cast<qreal>(piece) / pieces);
            painter.fillRect(stroke(near, far, cellSize()), shade(distance + length * (piece - 1) / pieces));
        }
    }

    // A swallowed drumstick makes the body wider where it is, less and less while it is digested.
    for (const size_t index : m_swallowed)
    {
        if (index == 0)
            continue; // shown by the head
        const qreal digested = std::min(1.0, (index - 1 + m_progress) / (kDigestSteps - 1));
        const QPointF at = center(place(m_snapshot.snakeBody[index]));
        painter.fillRect(stroke(at, at, cell * (1 + kBulge * (1 - digested))), shade(static_cast<qreal>(index)));
    }
}

void BoardWidget::drawHead(QPainter& painter, ArtImage& art, const std::vector<QPointF>& line, qreal drop)
{
    const qreal cell = cellSize();
    const qreal pixel = cell / kHeadArtBody;
    const QPoint forward = heading();

    painter.save();
    painter.translate(line.front() + QPointF(0, drop));
    painter.rotate(forward.x() > 0 ? 0 : forward.y() > 0 ? 90 : forward.x() < 0 ? 180 : 270);
    // In a turn the back of the head must not stick out on the other side of the corner.
    const qreal behind = (line.size() > 1 ? QLineF(line[0], line[1]).length() : cell) + cell / 2;
    painter.setClipRect(QRectF(-behind, -2 * cell, behind + 2 * cell, 4 * cell), Qt::IntersectClip);
    // The head gulps on a bite: it grows and shrinks back during the step.
    if (std::ranges::find(m_swallowed, size_t{0}) != m_swallowed.end())
    {
        const qreal gulp = 1 + kGulp * (1 - m_progress / 2);
        painter.scale(gulp, gulp);
    }
    // It starts half a cell behind its middle and its snout reaches past the cell.
    const QSizeF size = kHeadArt * pixel;
    art.paint(painter, QRectF(QPointF(-cell / 2, -size.height() / 2), size), ArtScale::Fill);
    painter.restore();
}
