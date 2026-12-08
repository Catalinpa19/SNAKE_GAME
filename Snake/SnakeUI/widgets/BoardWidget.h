#pragma once

#include "widgets/ArtImage.h"

#include "Types.h"

#include <QColor>
#include <QPointF>
#include <QVariantAnimation>
#include <QWidget>

#include <optional>
#include <vector>

class GuideWidget;
class QVBoxLayout;

// The checkerboard with the snake and the drumsticks. The logic moves one cell at a time; between two
// snapshots the snake slides from its old place to the new one. It opens its mouth near a drumstick, what
// it eats makes a bulge that is quickly digested, and its eyes turn into crosses when it dies.
class BoardWidget : public QWidget
{
public:
    static constexpr int kMinimumCell = 16;

    explicit BoardWidget(QWidget* parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

    QSize gridSize() const { return m_grid; } // columns x rows
    void setGridSize(const QSize& grid);
    // stepMs is the time the snake has to slide into place, 0 to show it there at once.
    void showSnapshot(const SnakeLogic::GameSnapshot& snapshot, int stepMs = 0);
    // A snake that crashed did not move, so its body cannot show which way it turned at the end.
    void turnHead(SnakeLogic::Direction direction);
    void setGroundColors(const QColor& light, const QColor& dark);
    void setSnakeColor(const QColor& color);
    void setGuideVisible(bool visible);

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    // The three looks of the head, each with the black outline used for its shadow.
    struct HeadArt
    {
        explicit HeadArt(const QString& name);

        ArtImage art;
        ArtImage shadow;
    };

    QRect boardRect() const;
    int cellSize() const; // also the thickness of the snake
    QPointF center(const QPointF& at) const; // pixel center of a (column, row) place, whole or in between
    std::vector<QPointF> spine() const;      // the line the body follows, from the head to the tail
    QPoint heading() const;
    bool drumstickAhead() const;
    bool stillBiting() const; // the drumstick just eaten is not under the head yet
    HeadArt& headLook();
    void updateOverlay();
    void drawGround(QPainter& painter) const;
    void drawDrumsticks(QPainter& painter);
    void drawDrumstick(QPainter& painter, const SnakeLogic::Position& position);
    void drawSnake(QPainter& painter);
    void drawBody(QPainter& painter, const std::vector<QPointF>& line) const;
    void drawHead(QPainter& painter, ArtImage& art, const std::vector<QPointF>& line, qreal drop);

    QSize m_grid{17, 15};
    SnakeLogic::GameSnapshot m_snapshot;
    SnakeLogic::Position m_previousTail;
    std::optional<SnakeLogic::Position> m_bitten;
    std::vector<size_t> m_swallowed; // body index of every drumstick not yet digested
    bool m_dead = false;
    std::optional<QPoint> m_turnedHead;
    QVariantAnimation m_step;
    qreal m_progress = 1.0; // how far the snake is on its way to the last snapshot
    QVariantAnimation m_pulse;
    qreal m_drumstickSize = 1.0; // in cells, changed by the pulse
    QColor m_light;
    QColor m_dark;
    QColor m_snake;
    ArtImage m_drumstick;
    HeadArt m_closedHead;
    HeadArt m_openHead;
    HeadArt m_deadHead;
    GuideWidget* m_guide;
    QVBoxLayout* m_overlay;
};
