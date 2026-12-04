#pragma once

#include <QColor>
#include <QPainter>
#include <QPoint>
#include <QRectF>
#include <QSize>

inline QRectF centeredSquare(const QPointF& center, qreal side)
{
    return QRectF(center - QPointF(side, side) / 2, QSizeF(side, side));
}

// The two-tone ground of the board and of the menu header.
inline void drawCheckerboard(QPainter& painter, const QPoint& origin, const QSize& grid, int cell,
                             const QColor& light, const QColor& dark)
{
    painter.save();
    painter.setRenderHint(QPainter::Antialiasing, false); // no seams between cells at fractional scales
    for (int row = 0; row < grid.height(); ++row)
    {
        for (int column = 0; column < grid.width(); ++column)
            painter.fillRect(QRect(origin + QPoint(column, row) * cell, QSize(cell, cell)),
                             (row + column) % 2 == 0 ? light : dark);
    }
    painter.restore();
}
