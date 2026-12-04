
#include "Game.h"
#include "IProgressService.h"
#include "IAchievementService.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace SnakeLogic
{
    namespace
    {
        int calculateBoardWidth(BoardSize size)
        {
            switch (size)
            {
            case BoardSize::Small:
                return 10;

            case BoardSize::Medium:
                return 17;

            case BoardSize::Large:
                return 24;
            }

            return 17;
        }

        int calculateBoardHeight(BoardSize size)
        {
            switch (size)
            {
            case BoardSize::Small:
                return 9;

            case BoardSize::Medium:
                return 15;

            case BoardSize::Large:
                return 21;
            }

            return 15;
        }

        std::vector<Position> createInitialSnake(int width, int height)
        {
            const int row = height / 2;
            const int column = width / 2;

            return {
                { row, column },
                { row, column - 1 },
                { row, column - 2 }
            };
        }

        Position getNextPosition(Position head, Direction direction)
        {
            switch (direction)
            {
            case Direction::Up:
                --head.row;
                break;

            case Direction::Down:
                ++head.row;
                break;

            case Direction::Left:
                --head.column;
                break;

            case Direction::Right:
                ++head.column;
                break;
            }

            return head;
        }
    }

    Game::Game(
        const GameSettings& gameSettings,
        const Services& gameServices,
        std::unique_ptr<IGameMode> mode
    )
        : settings(gameSettings),
        services(gameServices),
        gameMode(std::move(mode)),
        board(
            calculateBoardWidth(gameSettings.board),
            calculateBoardHeight(gameSettings.board)
        ),
        snake(
            createInitialSnake(
                calculateBoardWidth(gameSettings.board),
                calculateBoardHeight(gameSettings.board)
            ),
            Direction::Right
        )
    {
        if (!gameMode)
        {
            throw std::invalid_argument("Game mode cannot be null");
        }

        gameMode->setupBoard(settings);

        if (services.progress)
        {
            addObserver(services.progress.get());
        }

        if (services.achievements)
        {
            addObserver(services.achievements.get());
        }

        spawnApples();
    }

    bool Game::changeDirection(Direction direction)
    {
        if (state == GameState::GameOver || directionQueue.size() >= 2)
        {
            return false;
        }

        const Direction lastDirection = directionQueue.empty()
            ? snake.getDirection()
            : directionQueue.back();

        if (direction == lastDirection)
        {
            return false;
        }

        const bool opposite =
            (lastDirection == Direction::Up && direction == Direction::Down) ||
            (lastDirection == Direction::Down && direction == Direction::Up) ||
            (lastDirection == Direction::Left && direction == Direction::Right) ||
            (lastDirection == Direction::Right && direction == Direction::Left);

        if (opposite)
        {
            return false;
        }

        directionQueue.push_back(direction);
        return true;
    }

    int Game::getBoardWidth() const
    {
        return board.getWidth();
    }

    int Game::getBoardHeight() const
    {
        return board.getHeight();
    }

    void Game::tick()
    {
        if (state != GameState::Running)
        {
            return;
        }

        if (!directionQueue.empty())
        {
            const Direction nextDirection = directionQueue.front();
            directionQueue.pop_front();
            snake.changeDirection(nextDirection);
        }

        gameMode->onTick();

        const Position nextHead = getNextHeadPosition();

        if (gameMode->isCollision(
            nextHead,
            snake.getBody(),
            board.getWidth(),
            board.getHeight()))
        {
            finishGame(false);
            return;
        }

        const bool eatingApple = isAppleAt(nextHead);

        snake.move(eatingApple);

        if (eatingApple)
        {
            apples.erase(
                std::remove(apples.begin(), apples.end(), nextHead),
                apples.end()
            );

            ++score;
            gameMode->onAppleEaten();

            notifyAppleEaten();
            notifyScoreChanged();

            if (isBoardFull())
            {
                apples.clear();
                finishGame(true);
                return;
            }

            spawnApples();
        }
    }

    void Game::start()
    {
        if (state == GameState::Ready)
        {
            state = GameState::Running;
        }
    }

    void Game::pause()
    {
        if (state == GameState::Running)
        {
            state = GameState::Paused;
        }
    }

    void Game::resume()
    {
        if (state == GameState::Paused)
        {
            state = GameState::Running;
        }
    }


    void Game::abandon()
    {
        if (state == GameState::GameOver)
        {
            return;
        }

        

        directionQueue.clear();
        state = GameState::GameOver;
    }


    GameState Game::getState() const
    {
        return state;
    }

    int Game::getScore() const
    {
        return score;
    }

    const std::vector<Position>& Game::getSnakeBody() const
    {
        return snake.getBody();
    }

    const std::vector<Position>& Game::getApples() const
    {
        return apples;
    }

    void Game::addObserver(IGameObserver* observer)
    {
        if (observer == nullptr)
        {
            return;
        }

        const auto it = std::find(
            observers.begin(),
            observers.end(),
            observer
        );

        if (it == observers.end())
        {
            observers.push_back(observer);
        }
    }

    void Game::removeObserver(IGameObserver* observer)
    {
        observers.erase(
            std::remove(observers.begin(), observers.end(), observer),
            observers.end()
        );
    }

    void Game::notifyAppleEaten()
    {
        for (IGameObserver* observer : observers)
        {
            observer->onAppleEaten();
        }
    }

    void Game::notifyScoreChanged()
    {
        for (IGameObserver* observer : observers)
        {
            observer->onScoreChanged(score);
        }
    }

    void Game::notifyGameOver()
    {
        for (IGameObserver* observer : observers)
        {
            observer->onGameOver(score);
        }
    }

    Position Game::getNextHeadPosition() const
    {
        return getNextPosition(
            snake.getHead(),
            snake.getDirection()
        );
    }

    bool Game::isAppleAt(Position position) const
    {
        return std::find(
            apples.begin(),
            apples.end(),
            position
        ) != apples.end();
    }

    bool Game::isBoardFull() const
    {
        return snake.getBody().size() >=
            static_cast<std::size_t>(
                board.getWidth() * board.getHeight()
                );
    }

    void Game::notifyGameWon()
    {
        for (IGameObserver* observer : observers)
        {
            observer->onGameWon(score);
        }
    }

    void Game::spawnApples()
    {
        if (isBoardFull())
        {
            apples.clear();
            return;
        }

        const int targetAppleCount = std::max(0, settings.appleCount);

        std::vector<Position> occupiedPositions = snake.getBody();

        for (const Position& apple : apples)
        {
            occupiedPositions.push_back(apple);
        }

        while (static_cast<int>(apples.size()) < targetAppleCount)
        {
            if (occupiedPositions.size() >=
                static_cast<std::size_t>(
                    board.getWidth() * board.getHeight()
                    ))
            {
                break;
            }

            const Position apple = gameMode->spawnApple(
                occupiedPositions,
                board.getWidth(),
                board.getHeight()
            );

            if (!board.isInside(apple.row, apple.column))
            {
                break;
            }

            if (std::find(
                occupiedPositions.begin(),
                occupiedPositions.end(),
                apple
            ) != occupiedPositions.end())
            {
                break;
            }

            apples.push_back(apple);
            occupiedPositions.push_back(apple);
        }
    }

    void Game::finishGame(bool won)
    {
        if (state == GameState::GameOver)
        {
            return;
        }

        state = GameState::GameOver;
        directionQueue.clear();

        if (services.progress)
        {
            services.progress->updateHighScore(
                settings.mode,
                settings.board,
                score
            );
        }

        if (won)
        {
            notifyGameWon();
        }
        else
        {
            notifyGameOver();
        }
    }
}
