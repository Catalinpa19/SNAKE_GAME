#pragma once

#include "adapters/QtGameObserver.h"
#include "app/Catalog.h"
#include "app/SoundPlayer.h"
#include "app/UiState.h"

#include "IGame.h"

#include <QMainWindow>
#include <QTimer>

#include <deque>
#include <memory>

class AchievementsScreen;
class BackgroundWidget;
class GameScreen;
class HudButton;
class MainMenuScreen;
class PauseOverlay;
class ScreenNavigator;
class SettingsScreen;
class ShopScreen;
class Toast;

// The only part of the UI that talks to SnakeLogic: the screens emit what the player asked for, and the
// window passes it to the services and shows the result.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(SnakeLogic::Services services, QWidget* parent = nullptr);
    ~MainWindow() override;

    // The round created by Play, or nullptr outside the game screen.
    const SnakeLogic::IGame* round() const { return m_round.get(); }

protected:
    void changeEvent(QEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void createScreens();
    void createHudButtons();
    void connectMenu();
    void connectSettings();
    void connectShop();
    void connectGame();
    void connectObserver();

    void startRound();
    void steer(SnakeLogic::Direction direction);
    void advanceRound();
    void showRound();
    void showResult();
    void showOverlay();
    void announce(SnakeLogic::Achievement achievement);
    void raiseHud();
    void resetRoundView(); // stops the timers and hides the overlay
    void leaveRound();
    void refreshFromLogic();
    void applyColor(ColorKind kind, int color);
    void setAudioEnabled(bool enabled);
    void setPaused(bool paused);
    void positionOverlays();

    SnakeLogic::Services m_services;
    QtGameObserver m_observer;
    std::unique_ptr<SnakeLogic::IGame> m_round;
    QTimer m_roundTimer;  // drives IGame::tick()
    QTimer m_resultTimer; // leaves the end of a round visible before the result covers it
    bool m_roundWon = false;
    // The turns the round accepted and has not taken yet, one per step, and the one it took last.
    std::deque<SnakeLogic::Direction> m_turns;
    SnakeLogic::Direction m_heading = SnakeLogic::Direction::Right;
    UiState m_state;
    SoundPlayer m_sound;
    ScreenNavigator* m_navigator = nullptr;
    BackgroundWidget* m_background = nullptr;
    MainMenuScreen* m_menu = nullptr;
    SettingsScreen* m_settings = nullptr;
    AchievementsScreen* m_achievements = nullptr;
    ShopScreen* m_shop = nullptr;
    GameScreen* m_game = nullptr;
    PauseOverlay* m_pause = nullptr;
    Toast* m_toast = nullptr;
    HudButton* m_shopButton = nullptr;
    HudButton* m_soundButton = nullptr;
};
