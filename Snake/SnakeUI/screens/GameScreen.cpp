#include "screens/GameScreen.h"

#include "app/NumberFormat.h"
#include "app/SoundPlayer.h"
#include "app/Theme.h"
#include "widgets/ArtWidget.h"
#include "widgets/BoardWidget.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QVBoxLayout>

#include <algorithm>
#include <optional>

namespace
{
constexpr QSize kScoreIconSize(32, 32);

std::optional<SnakeLogic::Direction> directionFor(int key)
{
    using SnakeLogic::Direction;
    switch (key)
    {
    case Qt::Key_W:
    case Qt::Key_Up:
        return Direction::Up;
    case Qt::Key_S:
    case Qt::Key_Down:
        return Direction::Down;
    case Qt::Key_A:
    case Qt::Key_Left:
        return Direction::Left;
    case Qt::Key_D:
    case Qt::Key_Right:
        return Direction::Right;
    default:
        return std::nullopt;
    }
}

Sound soundFor(SnakeLogic::Direction direction)
{
    using SnakeLogic::Direction;
    switch (direction)
    {
    case Direction::Up:
        return Sound::Up;
    case Direction::Down:
        return Sound::Down;
    case Direction::Left:
        return Sound::Left;
    case Direction::Right:
        return Sound::Right;
    }
    return Sound::Right;
}
} // namespace

GameScreen::GameScreen(SoundPlayer& sound, QWidget* parent)
    : QWidget(parent)
    , m_sound(sound)
    , m_panel(new QFrame(this))
    , m_board(new BoardWidget(m_panel))
    , m_score(new QLabel(m_panel))
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_panel->setObjectName(QStringLiteral("panel"));
    auto* content = new QVBoxLayout(m_panel);
    content->setContentsMargins(Theme::PanelPadding, Theme::PanelPadding, Theme::PanelPadding, Theme::PanelPadding);
    content->setSpacing(Theme::Spacing);

    auto* topBar = new QHBoxLayout;
    topBar->addWidget(new ArtWidget(QStringLiteral("drumstick"), kScoreIconSize, m_panel));
    m_score->setObjectName(QStringLiteral("panelHeader"));
    topBar->addWidget(m_score);
    topBar->addStretch();
    content->addLayout(topBar);
    content->addWidget(m_board);

    reset();
}

QSize GameScreen::minimumSizeHint() const
{
    return panelSize(BoardWidget::kMinimumCell);
}

QSize GameScreen::panelSize(int cell) const
{
    const int padding = 2 * Theme::PanelPadding;
    const QSize board = m_board->gridSize() * cell;
    return {padding + board.width(), padding + kScoreIconSize.height() + Theme::Spacing + board.height()};
}

void GameScreen::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    layoutPanel();
}

void GameScreen::layoutPanel()
{
    const QSize grid = m_board->gridSize();
    const QSize overhead = panelSize(0);
    const int cell = std::max(BoardWidget::kMinimumCell, std::min((width() - overhead.width()) / grid.width(),
                                                                  (height() - overhead.height()) / grid.height()));
    QRect panel(QPoint(), panelSize(cell));
    panel.moveCenter(rect().center());
    m_panel->setGeometry(panel);
}

void GameScreen::reset()
{
    setScore(0);
    setGuideVisible(true);
    setFocus();
}

void GameScreen::setScore(int drumsticks)
{
    m_score->setText(formatCount(drumsticks));
}

void GameScreen::setBoardSize(const QSize& cells)
{
    m_board->setGridSize(cells);
    updateGeometry();
    layoutPanel();
}

void GameScreen::showSnapshot(const SnakeLogic::GameSnapshot& snapshot, int stepMs)
{
    m_board->showSnapshot(snapshot, stepMs);
}

void GameScreen::setGuideVisible(bool visible)
{
    m_board->setGuideVisible(visible);
}

void GameScreen::turnHead(SnakeLogic::Direction direction)
{
    m_board->turnHead(direction);
}

void GameScreen::setGroundColors(const QColor& light, const QColor& dark)
{
    m_board->setGroundColors(light, dark);
}

void GameScreen::setSnakeColor(const QColor& color)
{
    m_board->setSnakeColor(color);
}

void GameScreen::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape && !event->isAutoRepeat()) // held down, it would flicker the pause
    {
        emit pauseRequested();
        return;
    }

    const std::optional<SnakeLogic::Direction> direction = directionFor(event->key());
    if (!direction || event->isAutoRepeat())
    {
        QWidget::keyPressEvent(event);
        return;
    }

    setGuideVisible(false);
    emit directionRequested(*direction);
}

void GameScreen::playTurnSound(SnakeLogic::Direction direction)
{
    m_sound.play(soundFor(direction));
}
