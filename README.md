# Snake by Los Pollos Hermanos

A replica of Google's Snake, written in C++20 with Qt 6, with its own twist: every drumstick you eat is also
money, and achievements and the shop unlock new colors for the snake and the map. Progress is saved locally,
with no account needed.

<p align="center">
  <img src="docs/images/menu.png" width="420" alt="Main menu">
  <img src="docs/images/game.png" width="420" alt="A round in progress">
</p>

## Features

- **Classic mode** with three board sizes (10×9, 17×15 and 24×21), three speeds and 1, 3, 5 or 10 drumsticks on the board.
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

| Project | Role |
|---|---|
| `SnakeLogic` | game rules, progress and saving, in standard C++ |
| `SnakeUI` | screens, drawing, input and sounds, in Qt 6 |
| `SnakeTests` | GoogleTest and GoogleMock tests |

The UI talks to the logic only through the interfaces in `SnakeLogic/api`.

## Diagrams

**Use Case Diagram** ([PDF](docs/uml/UseCaseDiagram.pdf))

<img src="docs/uml/UseCaseDiagram.png" width="800" alt="Use Case Diagram">

**Class Diagram** ([PDF](docs/uml/ClassDiagram.pdf)). Yellow: API enums, green: API interfaces, purple: API
structures and `Factory`, blue: internal classes of `SnakeLogic/src`.

<img src="docs/uml/ClassDiagram.png" alt="Class Diagram">

## Design patterns

- **Observer:** the game and the achievements announce what happens, and the progress, the achievements and
  the UI listen.
- **Strategy and Registry:** every game mode is a separate class, so new modes can be added easily.
- **Factory:** creates the services and the rounds, hiding how they are implemented.

## Requirements

- Windows x64
- Visual Studio 2026 with the C++ desktop workload
- Qt 6.12.0 `msvc2022_64` in `C:\Qt\6.12.0\msvc2022_64`, with the Qt Multimedia and Qt SVG modules
- Qt Visual Studio Tools extension
- GoogleTest and GoogleMock, restored through NuGet

## Saved progress

The profile is kept in `%APPDATA%\Snake\profile.json`: drumsticks, statistics, high scores, unlocked and
equipped colors and achievements. Delete the file to start over.
