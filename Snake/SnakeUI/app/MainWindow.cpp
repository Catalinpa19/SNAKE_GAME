#include "app/MainWindow.h"

#include "app/ScreenNavigator.h"
#include "screens/AchievementsScreen.h"
#include "screens/GameScreen.h"
#include "screens/MainMenuScreen.h"
#include "screens/PauseOverlay.h"
#include "screens/SettingsScreen.h"
#include "screens/ShopScreen.h"
#include "widgets/BackgroundWidget.h"
#include "widgets/HudButton.h"
#include "widgets/ListRow.h"
#include "widgets/MenuHeaderWidget.h"
#include "widgets/Toast.h"

#include "Factory.h"

#include <QEvent>
#include <QKeyEvent>
#include <QStackedWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace
{
constexpr int kHudMargin = 16;
const QSize kMinimumWindowSize(720, 780);
constexpr int kResultDelayMs = 1100;

// LOGIC: copy of the board sizes in SnakeLogic (columns x rows). Replace with IGame::getBoardWidth() and
// getBoardHeight() as soon as IGame has them.
QSize boardCells(BoardSize board)
{
    switch (board)
    {
    case BoardSize::Small:
        return {15, 15};
    case BoardSize::Medium:
        return {25, 25};
    case BoardSize::Large:
        return {35, 35};
    }
    return {25, 25};
}

// Time between two steps of the snake, in milliseconds.
int stepInterval(GameSpeed speed)
{
    switch (speed)
    {
    case GameSpeed::Slow:
        return 180;
    case GameSpeed::Normal:
        return 135;
    case GameSpeed::Fast:
        return 95;
    }
    return 135;
}

SnakeLogic::Direction opposite(SnakeLogic::Direction direction)
{
    using SnakeLogic::Direction;
    switch (direction)
    {
    case Direction::Up:
        return Direction::Down;
    case Direction::Down:
        return Direction::Up;
    case Direction::Left:
        return Direction::Right;
    case Direction::Right:
        return Direction::Left;
    }
    return direction;
}

// Where a snake that has not moved yet is looking: away from its neck.
SnakeLogic::Direction headingOf(const SnakeLogic::IGame& round)
{
    using SnakeLogic::Direction;
    const auto& body = round.getSnakeBody();
    if (body[0].row != body[1].row)
        return body[0].row < body[1].row ? Direction::Up : Direction::Down;
    return body[0].column < body[1].column ? Direction::Left : Direction::Right;
}
} // namespace

MainWindow::MainWindow(SnakeLogic::Services services, QWidget* parent)
    : QMainWindow(parent)
    , m_services(std::move(services))
{
    m_state.load(m_services);
    m_services.achievements->addObserver(&m_observer);

    setWindowTitle(tr("Snake"));
    resize(800, 800);
    setMinimumSize(kMinimumWindowSize);

    createScreens();
    createHudButtons();
    connectMenu();
    connectSettings();
    connectShop();
    connectGame();
    connectObserver();
    refreshFromLogic();

    for (PanelScreen* screen : std::initializer_list<PanelScreen*>{m_settings, m_achievements, m_shop})
        connect(screen, &PanelScreen::backRequested, this, [this] { m_navigator->goTo(Screen::MainMenu); });

    m_navigator->goTo(Screen::MainMenu);
}

MainWindow::~MainWindow()
{
    // The service can outlive the window, so it must not keep a pointer to the observer.
    m_services.achievements->removeObserver(&m_observer);
}

void MainWindow::createScreens()
{
    m_background = new BackgroundWidget(this);
    auto* layout = new QVBoxLayout(m_background);
    layout->setContentsMargins(0, 0, 0, 0);
    auto* stack = new QStackedWidget(m_background);
    layout->addWidget(stack);
    setCentralWidget(m_background);

    m_navigator = new ScreenNavigator(stack, this);
    m_menu = new MainMenuScreen;
    m_settings = new SettingsScreen(m_state);
    m_achievements = new AchievementsScreen(m_state);
    m_shop = new ShopScreen(m_state);
    m_game = new GameScreen(m_sound);
    m_pause = new PauseOverlay(m_background);
    m_toast = new Toast(tr("Achievement unlocked!"), m_background);

    m_navigator->addScreen(Screen::MainMenu, m_menu);
    m_navigator->addScreen(Screen::Settings, m_settings);
    m_navigator->addScreen(Screen::Achievements, m_achievements);
    m_navigator->addScreen(Screen::Shop, m_shop);
    m_navigator->addScreen(Screen::Game, m_game, true);

    connect(m_navigator, &ScreenNavigator::screenChanged, this, [this](Screen screen) {
        m_shopButton->setVisible(screen != Screen::Game);
        if (screen != Screen::Game)
            refreshFromLogic();
    });
}

void MainWindow::createHudButtons()
{
    m_shopButton = new HudButton(QStringLiteral(":/icons/shop.svg"), m_background);
    m_shopButton->setToolTip(tr("Shop"));
    m_soundButton = new HudButton({}, m_background);
    m_soundButton->setFocusPolicy(Qt::NoFocus); // clicking it must not take the keys away from the game
    setAudioEnabled(m_audioEnabled);

    m_background->installEventFilter(this);
    positionOverlays();

    connect(m_shopButton, &QAbstractButton::clicked, this, [this] { m_navigator->goTo(Screen::Shop); });
    connect(m_soundButton, &QAbstractButton::clicked, this, [this] { setAudioEnabled(!m_audioEnabled); });
}

void MainWindow::connectMenu()
{
    connect(m_menu, &MainMenuScreen::playRequested, this, &MainWindow::startRound);
    connect(m_menu, &MainMenuScreen::settingsRequested, this, [this] { m_navigator->goTo(Screen::Settings); });
    connect(m_menu, &MainMenuScreen::achievementsRequested, this, [this] { m_navigator->goTo(Screen::Achievements); });
}

void MainWindow::connectSettings()
{
    connect(m_settings, &SettingsScreen::fruitCountSelected, this, [this](int count) { m_state.settings.appleCount = count; });
    connect(m_settings, &SettingsScreen::speedSelected, this, [this](GameSpeed speed) { m_state.settings.speed = speed; });
    connect(m_settings, &SettingsScreen::boardSizeSelected, this, [this](BoardSize board) {
        m_state.settings.board = board;
        refreshFromLogic(); // every board size has its own high score
    });
    connect(m_settings, &SettingsScreen::colorSelected, this, [this](ColorKind kind, int color) {
        m_services.skins->equipColor(kind, color);
        refreshFromLogic();
    });
}

void MainWindow::connectShop()
{
    connect(m_shop, &ShopScreen::purchaseRequested, this, [this](ColorKind kind, int color) {
        if (m_services.skins->unlockColor(kind, color))
            refreshFromLogic();
    });
}

void MainWindow::connectGame()
{
    connect(m_game, &GameScreen::directionRequested, this, &MainWindow::steer);
    connect(m_game, &GameScreen::pauseRequested, this, [this] { setPaused(true); });
    connect(m_pause, &PauseOverlay::resumeRequested, this, [this] { setPaused(false); });
    connect(m_pause, &PauseOverlay::playAgainRequested, this, &MainWindow::startRound);
    connect(m_pause, &PauseOverlay::leaveRequested, this, &MainWindow::leaveRound);
    connect(&m_roundTimer, &QTimer::timeout, this, &MainWindow::advanceRound);
    m_roundTimer.setTimerType(Qt::PreciseTimer);
    m_resultTimer.setSingleShot(true);
    m_resultTimer.setInterval(kResultDelayMs);
    connect(&m_resultTimer, &QTimer::timeout, this, &MainWindow::showResult);
}

void MainWindow::connectObserver()
{
    connect(&m_observer, &QtGameObserver::appleEaten, this, [this] { m_sound.play(Sound::Eat); });
    connect(&m_observer, &QtGameObserver::scoreChanged, m_game, &GameScreen::setScore);
    connect(&m_observer, &QtGameObserver::gameOver, this, [this] {
        m_sound.play(Sound::Hurt);
        refreshFromLogic();
    });
    connect(&m_observer, &QtGameObserver::gameWon, this, [this] {
        m_roundWon = true;
        m_sound.play(Sound::Win);
        refreshFromLogic();
    });
    connect(&m_observer, &QtGameObserver::achievementUnlocked, this, &MainWindow::announce);
}

void MainWindow::announce(SnakeLogic::Achievement achievement)
{
    refreshFromLogic(); // the reward is already given: balance and unlocked colors may have changed
    const auto it = std::ranges::find(m_state.achievements, achievement, &AchievementInfo::id);
    if (it != m_state.achievements.end())
        m_toast->push(AchievementsScreen::createRow(*it, m_state, false));
}

void MainWindow::startRound()
{
    m_roundTimer.stop();
    m_resultTimer.stop();
    m_pause->hide();
    m_roundWon = false;
    m_round = SnakeLogic::Factory::createGame(m_state.settings, m_services);
    m_round->addObserver(&m_observer);
    m_heading = headingOf(*m_round);

    m_game->setBoardSize(boardCells(m_state.settings.board));
    m_navigator->goTo(Screen::Game);
    m_game->reset();
    showRound();
}

void MainWindow::steer(SnakeLogic::Direction direction)
{
    if (!m_round)
        return;

    const bool waiting = m_round->getState() == SnakeLogic::GameState::Ready;
    if (!waiting && m_round->getState() != SnakeLogic::GameState::Running)
        return;

    // The snake cannot turn back on itself. Once it moves, the way it already goes is not a turn either,
    // but before that, it is what starts the round.
    if (direction == opposite(m_heading) || (!waiting && direction == m_heading))
    {
        if (waiting)
            m_game->setGuideVisible(true);
        return;
    }

    m_heading = direction;
    m_round->changeDirection(direction);
    m_game->playTurnSound(direction);
    if (waiting)
    {
        m_round->start();
        m_roundTimer.start(stepInterval(m_state.settings.speed));
    }
}

void MainWindow::advanceRound()
{
    m_round->tick();
    showRound();
    if (m_round->getState() != SnakeLogic::GameState::GameOver)
        return;

    m_roundTimer.stop();
    m_resultTimer.start();
}

void MainWindow::showResult()
{
    m_pause->setResult(m_roundWon, m_round->getScore());
    m_pause->raise();
    raiseHud();
    m_pause->show();
}

void MainWindow::showRound()
{
    m_game->showSnapshot({m_round->getState(), m_round->getSnakeBody(), m_round->getApples(), m_round->getScore()},
                         stepInterval(m_state.settings.speed));
}

void MainWindow::leaveRound()
{
    m_roundTimer.stop();
    m_resultTimer.stop();
    m_pause->hide();
    m_round.reset();
    m_navigator->goTo(Screen::MainMenu);
}

void MainWindow::refreshFromLogic()
{
    m_state.load(m_services);
    m_shop->refresh(m_state);
    m_achievements->refresh(m_state);
    m_settings->refresh(m_state);
    for (const ColorKind kind : kColorKinds)
        applyColor(kind, m_state.equipped(kind));
    for (MenuHeaderWidget* header : {m_menu->header(), m_pause->header()})
        header->setScores(m_state.applesBalance, m_state.bestScore);
}

void MainWindow::applyColor(ColorKind kind, int color)
{
    const Palette palette = Catalog::palette(kind, color);
    for (MenuHeaderWidget* header : {m_menu->header(), m_pause->header()})
    {
        if (kind == ColorKind::Snake)
            header->setSnakeColor(QColor(palette.base));
        else
            header->setGroundColors(QColor(palette.base), QColor(palette.shade));
    }
    if (kind == ColorKind::Snake)
        m_game->setSnakeColor(QColor(palette.base));
    else
        m_game->setGroundColors(QColor(palette.base), QColor(palette.shade));
}

void MainWindow::setAudioEnabled(bool enabled)
{
    m_audioEnabled = enabled;
    m_sound.setEnabled(enabled);
    m_soundButton->setIcon(enabled ? QStringLiteral(":/icons/sound_on.svg") : QStringLiteral(":/icons/sound_off.svg"));
    m_soundButton->setToolTip(enabled ? tr("Sound on") : tr("Sound off"));
}

void MainWindow::setPaused(bool paused)
{
    // A finished round cannot be paused: its result is about to show.
    if (paused && m_round && m_round->getState() == SnakeLogic::GameState::GameOver)
        return;

    if (paused)
    {
        m_roundTimer.stop();
        if (m_round)
            m_round->pause();
        refreshFromLogic(); // the drumsticks eaten so far are already in the balance
        m_pause->setSummary(Catalog::modeName(m_state.settings.mode), Catalog::speedName(m_state.settings.speed),
                            Catalog::boardSizeName(m_state.settings.board));
        m_pause->raise();
        raiseHud();
        m_pause->show();
    }
    else
    {
        if (m_round)
        {
            m_round->resume();
            if (m_round->getState() == SnakeLogic::GameState::Running)
                m_roundTimer.start(stepInterval(m_state.settings.speed));
        }
        m_pause->hide();
        m_game->setFocus();
    }
}

// A running round must not go on while the player is in another window.
void MainWindow::changeEvent(QEvent* event)
{
    QMainWindow::changeEvent(event);
    if (event->type() == QEvent::ActivationChange && !isActiveWindow() && m_round &&
        m_round->getState() == SnakeLogic::GameState::Running)
        setPaused(true);
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_background && event->type() == QEvent::Resize)
        positionOverlays();
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::keyPressEvent(QKeyEvent* event)
{
    const Screen screen = m_navigator->current();
    const bool leavesWithEscape = screen == Screen::Settings || screen == Screen::Achievements || screen == Screen::Shop;
    if (event->key() == Qt::Key_Escape && leavesWithEscape)
        m_navigator->goTo(Screen::MainMenu);
    else
        QMainWindow::keyPressEvent(event);
}

void MainWindow::positionOverlays()
{
    m_pause->setGeometry(m_background->rect());
    m_shopButton->move(kHudMargin, kHudMargin);
    m_soundButton->move(m_background->width() - kHudMargin - m_soundButton->width(), kHudMargin);
    m_shopButton->raise();
    if (m_pause->isVisible())
        m_pause->raise();
    m_toast->reposition();
    raiseHud();
}

// What stays above the pause overlay.
void MainWindow::raiseHud()
{
    m_toast->raise();
    m_soundButton->raise();
}
