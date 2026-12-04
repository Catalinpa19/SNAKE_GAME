#include "app/MainWindow.h"
#include "app/Theme.h"

#include "Factory.h"

#include <QApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QScreen>
#include <QStandardPaths>
#include <QtSvg/QSvgRenderer>

namespace
{
constexpr qreal kNeededHeight = 840; // the window at its starting size, with its title bar

// On a screen lower than the window (a laptop at 150% display scaling, for example) the whole UI is drawn
// smaller. Qt reads the factor only while the application starts, so the screen is measured before.
void fitToScreen(int argc, char* argv[])
{
    qreal factor = 1.0;
    {
        const QGuiApplication probe(argc, argv);
        factor = QGuiApplication::primaryScreen()->availableGeometry().height() / kNeededHeight;
    }
    if (factor < 1.0)
    {
        bool set = false;
        const qreal current = qEnvironmentVariable("QT_SCALE_FACTOR").toDouble(&set);
        qputenv("QT_SCALE_FACTOR", QByteArray::number((set ? current : 1.0) * factor));
    }
}

QIcon makeAppIcon()
{
    QSvgRenderer renderer(QStringLiteral(":/art/drumstick.svg"));
    QIcon icon;
    for (const int size : {16, 32, 48, 64, 128, 256})
    {
        QPixmap pixmap(size, size);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        renderer.render(&painter, QRectF(0, 0, size, size));
        icon.addPixmap(pixmap);
    }
    return icon;
}

// SnakeLogic saves the profile but does not know the system folders, so the UI picks the place.
std::string profilePath()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return (folder + QStringLiteral("/profile.json")).toLocal8Bit().toStdString();
}
} // namespace

int main(int argc, char* argv[])
{
    fitToScreen(argc, argv);

    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Snake"));
    app.setWindowIcon(makeAppIcon());
    app.setStyleSheet(Theme::styleSheet());

    MainWindow window(SnakeLogic::Factory::createServices(profilePath()));
    window.show();
    return app.exec();
}
