#pragma once

#include "IGameObserver.h"
#include "IProgressService.h"

#include <gmock/gmock.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace SnakeTestSupport
{
// A profile file in its own temporary folder, removed with the object, so that every test starts from zero.
class TempProfile
{
public:
    TempProfile()
        : folder(std::filesystem::temp_directory_path() /
                 ("snake_tests_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + "_" +
                  std::to_string(++counter())))
    {
        std::filesystem::create_directories(folder);
    }

    ~TempProfile()
    {
        std::error_code ignored;
        std::filesystem::remove_all(folder, ignored);
    }

    TempProfile(const TempProfile&) = delete;
    TempProfile& operator=(const TempProfile&) = delete;

    std::string path() const { return (folder / "profile.json").string(); }
    std::string temporaryPath() const { return path() + ".tmp"; }
    bool exists() const { return std::filesystem::exists(path()); }

    void write(const std::string& text) const { std::ofstream(path()) << text; }

    std::string read() const
    {
        std::ifstream input(path());
        std::stringstream text;
        text << input.rdbuf();
        return text.str();
    }

private:
    static int& counter()
    {
        static int value = 0;
        return value;
    }

    std::filesystem::path folder;
};

class MockAchievementObserver : public SnakeLogic::IGameObserver
{
public:
    MOCK_METHOD(void, onAchievementUnlocked, (SnakeLogic::Achievement), (override));
};

class MockProgressService : public SnakeLogic::IProgressService
{
public:
    MOCK_METHOD(int, getApplesBalance, (), (const, override));
    MOCK_METHOD(int, getApplesLifetime, (), (const, override));
    MOCK_METHOD(int, getGamesPlayed, (), (const, override));
    MOCK_METHOD(int, getDeaths, (), (const, override));
    MOCK_METHOD(int, getWins, (), (const, override));
    MOCK_METHOD(int, getHighScore, (SnakeLogic::GameModeId, SnakeLogic::BoardSize), (const, override));
    MOCK_METHOD(bool, trySpendApples, (int), (override));
    MOCK_METHOD(void, updateHighScore, (SnakeLogic::GameModeId, SnakeLogic::BoardSize, int), (override));
};
}
