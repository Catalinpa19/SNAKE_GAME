#pragma once

#include <QList>
#include <QString>
#include <QtSvg/QSvgRenderer>

#include <utility>

class QPainter;

using ArtReplacements = QList<std::pair<QString, QString>>;

struct ArtSpec
{
    ArtSpec(const QString& name = {}, const ArtReplacements& replacements = {})
        : name(name)
        , replacements(replacements)
    {
    }

    QString name;
    ArtReplacements replacements;
};

enum class ArtScale
{
    WholePixels, // the largest whole-pixel scale that fits, so the edges stay sharp
    Fill         // exactly the target, for art that has to follow the size of a board cell
};

// Pixel-art SVG from ":/art/<name>.svg".
class ArtImage
{
public:
    explicit ArtImage(const ArtSpec& spec);

    void setReplacements(const ArtReplacements& replacements);
    void paint(QPainter& painter, const QRectF& target, ArtScale mode = ArtScale::WholePixels);

private:
    QString m_name;
    QSvgRenderer m_renderer;
};
