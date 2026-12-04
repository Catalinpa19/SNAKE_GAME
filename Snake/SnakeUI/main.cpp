#include "app/MainWindow.h"
#include "app/Theme.h"

#include "Factory.h"

#include <QApplication>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QStandardPaths>
#include <QtSvg/QSvgRenderer>

namespace
{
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
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Snake"));
    app.setWindowIcon(makeAppIcon());
    app.setStyleSheet(Theme::styleSheet());

    MainWindow window(SnakeLogic::Factory::createServices(profilePath()));
    window.show();
    return app.exec();
}
