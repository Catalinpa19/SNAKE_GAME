# Snake by Los Pollos Hermanos

A replica of Google's Snake, written in C++20 with Qt 6, with its own twist: every drumstick you eat is also
money, and achievements and the shop unlock new colors for the snake and the map. Progress is saved locally,
with no account needed.

<p align="center">
  <img src="docs/images/menu.png" width="420" alt="Main menu">
  <img src="docs/images/game.png" width="420" alt="A round in progress">
</p>

## Features

- **Classic mode** with three board sizes, three speeds and 1, 3, 5 or 10 drumsticks on the board.
- **A chicken-hatted snake** drawn in pixel art: it slides smoothly, opens its mouth near food, digests what
  it eats and gets crosses for eyes when it crashes.
- **Drumsticks as currency**, spent in the shop on snake and map colors.
- **13 achievements** for eating, losing and winning, each with a reward and an in-game notification.
- **High score** for every board size.
- **Sounds** for turning, eating, crashing and winning, which can be muted at any time.
- **Pause** with `Esc`, and automatically when you switch to another window.

## Screenshots

| Settings | Shop |
|---|---|
| <img src="docs/images/settings.png" width="400" alt="Settings"> | <img src="docs/images/shop.png" width="400" alt="Shop"> |
| **Achievements** | **Start of a round** |
| <img src="docs/images/achievements.png" width="400" alt="Achievements"> | <img src="docs/images/start.png" width="400" alt="Start of a round"> |
| **Pause** | **Game over** |
| <img src="docs/images/pause.png" width="400" alt="Pause"> | <img src="docs/images/over.png" width="400" alt="Game over"> |

## How to play

| Action | Keys |
|---|---|
| Start a round and turn | Arrow keys or `W` `A` `S` `D` |
| Pause and resume | `Esc` |
| Leave Settings, Shop or Achievements | `Esc` or the *Back* button |
| Shop | Button in the top left corner |
| Sound on / off | Button in the top right corner |

Eat the drumsticks and avoid the walls and your own body. You win a round by filling the whole board.

## Architecture

The solution has three projects:

| Project | Type | Contents |
|---|---|---|
| `SnakeLogic` | static library, standard C++ only | game rules, progress, colors, achievements and saving |
| `SnakeUI` | Qt 6 Widgets application | screens, drawing, input, sounds |
| `SnakeTests` | console application | GoogleTest and GoogleMock tests |

`SnakeUI` includes only `SnakeLogic/api`, which holds interfaces, enums and plain structures. The logic knows
nothing about Qt or real time: the UI drives it with a timer and tells it where to save.

```text
Snake/
├── SnakeLogic/
│   ├── api/          public interfaces, enums and types
│   └── src/Game/     private implementations
├── SnakeUI/
│   ├── adapters/     QtGameObserver: logic notifications as Qt signals
│   ├── app/          MainWindow, navigation, catalog, sounds
│   ├── screens/      menu, settings, shop, achievements, game, pause
│   ├── widgets/      board, buttons, lists, notification
│   └── resources/    pixel art, icons and sounds
└── SnakeTests/       tests, grouped like the UI folders
```

## Design patterns

### Observer

The game and the achievement service are the subjects. Whoever implements `IGameObserver` is told what
happens, without the subjects knowing who listens.

```mermaid
flowchart LR
    Game -->|apple eaten, game over, game won| Progress[ProgressService]
    Game -->|apple eaten, game over, game won| Achievements[AchievementService]
    Game -->|apple eaten, score, game over| Observer[QtGameObserver]
    Achievements -->|achievement unlocked| Observer
    Observer -->|Qt signals| Window[MainWindow]
```

### Strategy and Registry

A game mode implements `IGameMode` (collisions, where food appears, what happens on every step) and is created
through `GameModeRegistry`, so a new mode does not change the `Game` class.

### Factory

`Factory` creates the services and the rounds and hands out interfaces, keeping the implementations private.

## Building

Requirements:

- Windows x64 and Visual Studio 2026 with the C++ desktop workload (toolset `v145`);
- Qt **6.12.0** `msvc2022_64`, installed in `C:\Qt\6.12.0\msvc2022_64`, with the *Qt Multimedia* and *Qt SVG*
  modules;
- the **Qt Visual Studio Tools** extension.

Steps:

1. Open `Snake/Snake.slnx`.
2. Right-click the solution and choose **Restore NuGet Packages** (GoogleTest and GoogleMock).
3. Select the `x64` platform, set `SnakeUI` as the startup project and press **F5**.

To run the tests, set `SnakeTests` as the startup project and run it.

When starting the executable outside Visual Studio, add Qt to the path first:

```powershell
$env:PATH="C:\Qt\6.12.0\msvc2022_64\bin;$env:PATH"; .\Snake\x64\Debug\SnakeUI.exe
```

## Saved progress

The profile is kept in `%APPDATA%\Snake\profile.json`: drumsticks, statistics, high scores, unlocked and
equipped colors and achievements. Delete the file to start over.
