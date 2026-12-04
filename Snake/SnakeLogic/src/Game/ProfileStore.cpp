
#include "ProfileStore.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <system_error>

namespace SnakeLogic
{
    namespace
    {
        int readInt(
            const std::string& json,
            const std::string& key,
            int defaultValue
        )
        {
            const std::regex pattern(
                "\"" + key + "\"\\s*:\\s*(-?[0-9]+)"
            );

            std::smatch match;

            if (!std::regex_search(json, match, pattern))
            {
                return defaultValue;
            }

            try
            {
                return std::stoi(match[1].str());
            }
            catch (...)
            {
                return defaultValue;
            }
        }

        std::string readArray(
            const std::string& json,
            const std::string& key
        )
        {
            const std::regex pattern(
                "\"" + key + "\"\\s*:\\s*\\[([^\\]]*)\\]"
            );

            std::smatch match;

            if (!std::regex_search(json, match, pattern))
            {
                return {};
            }

            return match[1].str();
        }

        std::string readObject(
            const std::string& json,
            const std::string& key
        )
        {
            const std::regex pattern(
                "\"" + key + "\"\\s*:\\s*\\{([^}]*)\\}"
            );

            std::smatch match;

            if (!std::regex_search(json, match, pattern))
            {
                return {};
            }

            return match[1].str();
        }

        std::vector<int> readIntArray(const std::string& content)
        {
            std::vector<int> values;
            const std::regex pattern("-?[0-9]+");

            for (
                auto it = std::sregex_iterator(
                    content.begin(),
                    content.end(),
                    pattern
                );
                it != std::sregex_iterator();
                ++it
                )
            {
                try
                {
                    values.push_back(std::stoi(it->str()));
                }
                catch (...)
                {
                }
            }

            return values;
        }

        std::unordered_map<int, int> readIntMap(const std::string& content)
        {
            std::unordered_map<int, int> values;
            const std::regex pattern(
                "\"([0-9]+)\"\\s*:\\s*(-?[0-9]+)"
            );

            for (
                auto it = std::sregex_iterator(
                    content.begin(),
                    content.end(),
                    pattern
                );
                it != std::sregex_iterator();
                ++it
                )
            {
                try
                {
                    values[std::stoi((*it)[1].str())] =
                        std::stoi((*it)[2].str());
                }
                catch (...)
                {
                }
            }

            return values;
        }

        void writeIntArray(
            std::ofstream& output,
            const std::vector<int>& values
        )
        {
            output << "[";

            for (std::size_t i = 0; i < values.size(); ++i)
            {
                if (i > 0)
                {
                    output << ", ";
                }

                output << values[i];
            }

            output << "]";
        }

        std::vector<int> uniqueValidColors(
            const std::vector<int>& values,
            ColorKind kind
        )
        {
            std::vector<int> result;

            for (int value : values)
            {
                const int maxValue = kind == ColorKind::Snake
                    ? static_cast<int>(SnakeColor::White)
                    : static_cast<int>(MapColor::Bone);

                if (value < 0 || value > maxValue)
                {
                    continue;
                }

                if (std::find(
                    result.begin(),
                    result.end(),
                    value
                ) == result.end())
                {
                    result.push_back(value);
                }
            }

            return result;
        }
    }

    ProfileStore::ProfileStore(const std::string& path)
        : filePath(path)
    {
        load();
    }

    bool ProfileStore::isValidColor(ColorKind kind, int color)
    {
        if (kind == ColorKind::Snake)
        {
            return color >= static_cast<int>(SnakeColor::Blue) &&
                color <= static_cast<int>(SnakeColor::White);
        }

        return color >= static_cast<int>(MapColor::Sand) &&
            color <= static_cast<int>(MapColor::Bone);
    }

    bool ProfileStore::isValidAchievement(int value)
    {
        return value >= static_cast<int>(Achievement::Eat1) &&
            value <= static_cast<int>(Achievement::Win10);
    }

    void ProfileStore::load()
    {
        if (filePath.empty())
        {
            return;
        }

        std::ifstream input(filePath);

        if (!input)
        {
            save();
            return;
        }

        const std::string json{
            std::istreambuf_iterator<char>{input},
            std::istreambuf_iterator<char>{}
        };

        applesBalance = std::max(0, readInt(json, "applesBalance", 0));
        applesLifetime = std::max(0, readInt(json, "applesLifetime", 0));
        gamesPlayed = std::max(0, readInt(json, "gamesPlayed", 0));
        deaths = std::max(0, readInt(json, "deaths", 0));
        wins = std::max(0, readInt(json, "wins", 0));

        unlockedSnakeColors = uniqueValidColors(
            readIntArray(readArray(json, "unlockedSnakeColors")),
            ColorKind::Snake
        );

        unlockedMapColors = uniqueValidColors(
            readIntArray(readArray(json, "unlockedMapColors")),
            ColorKind::Map
        );

        const int defaultSnake = static_cast<int>(SnakeColor::Blue);
        const int defaultMap = static_cast<int>(MapColor::Sand);

        if (std::find(
            unlockedSnakeColors.begin(),
            unlockedSnakeColors.end(),
            defaultSnake
        ) == unlockedSnakeColors.end())
        {
            unlockedSnakeColors.push_back(defaultSnake);
        }

        if (std::find(
            unlockedMapColors.begin(),
            unlockedMapColors.end(),
            defaultMap
        ) == unlockedMapColors.end())
        {
            unlockedMapColors.push_back(defaultMap);
        }

        const int loadedSnake = readInt(
            json,
            "equippedSnakeColor",
            defaultSnake
        );

        equippedSnakeColor = isValidColor(ColorKind::Snake, loadedSnake) &&
            std::find(
                unlockedSnakeColors.begin(),
                unlockedSnakeColors.end(),
                loadedSnake
            ) != unlockedSnakeColors.end()
            ? loadedSnake
            : defaultSnake;

        const int loadedMap = readInt(
            json,
            "equippedMapColor",
            defaultMap
        );

        equippedMapColor = isValidColor(ColorKind::Map, loadedMap) &&
            std::find(
                unlockedMapColors.begin(),
                unlockedMapColors.end(),
                loadedMap
            ) != unlockedMapColors.end()
            ? loadedMap
            : defaultMap;

        unlockedAchievements.clear();

        for (int value : readIntArray(readArray(json, "unlockedAchievements")))
        {
            if (!isValidAchievement(value))
            {
                continue;
            }

            const auto achievement = static_cast<Achievement>(value);

            if (std::find(
                unlockedAchievements.begin(),
                unlockedAchievements.end(),
                achievement
            ) == unlockedAchievements.end())
            {
                unlockedAchievements.push_back(achievement);
            }
        }

        highScores = readIntMap(readObject(json, "highScores"));

        for (auto& entry : highScores)
        {
            entry.second = std::max(0, entry.second);
        }
    }

    void ProfileStore::save() const
    {
        if (filePath.empty())
        {
            return;
        }

        const std::filesystem::path path(filePath);

        if (!path.parent_path().empty())
        {
            std::error_code error;
            std::filesystem::create_directories(path.parent_path(), error);

            if (error)
            {
                return;
            }
        }

        const std::string temporaryPath = filePath + ".tmp";

        std::ofstream output(
            temporaryPath,
            std::ios::out | std::ios::trunc
        );

        if (!output)
        {
            return;
        }

        output << "{\n";
        output << "  \"applesBalance\": " << applesBalance << ",\n";
        output << "  \"applesLifetime\": " << applesLifetime << ",\n";
        output << "  \"gamesPlayed\": " << gamesPlayed << ",\n";
        output << "  \"deaths\": " << deaths << ",\n";
        output << "  \"wins\": " << wins << ",\n";
        output << "  \"equippedSnakeColor\": " << equippedSnakeColor << ",\n";
        output << "  \"equippedMapColor\": " << equippedMapColor << ",\n";

        output << "  \"unlockedSnakeColors\": ";
        writeIntArray(output, unlockedSnakeColors);
        output << ",\n";

        output << "  \"unlockedMapColors\": ";
        writeIntArray(output, unlockedMapColors);
        output << ",\n";

        output << "  \"unlockedAchievements\": [";

        for (std::size_t i = 0; i < unlockedAchievements.size(); ++i)
        {
            if (i > 0)
            {
                output << ", ";
            }

            output << static_cast<int>(unlockedAchievements[i]);
        }

        output << "],\n";
        output << "  \"highScores\": {";

        bool firstHighScore = true;

        for (const auto& [key, highScore] : highScores)
        {
            if (!firstHighScore)
            {
                output << ", ";
            }

            output << "\"" << key << "\": " << highScore;
            firstHighScore = false;
        }

        output << "}\n";
        output << "}\n";

        output.close();

        if (!output)
        {
            std::error_code error;
            std::filesystem::remove(temporaryPath, error);
            return;
        }

        std::error_code error;
        std::filesystem::rename(temporaryPath, filePath, error);

        if (error)
        {
            std::error_code removeError;
            std::filesystem::remove(filePath, removeError);

            error.clear();
            std::filesystem::rename(temporaryPath, filePath, error);
        }

        if (error)
        {
            std::error_code removeError;
            std::filesystem::remove(temporaryPath, removeError);
        }
    }

    int ProfileStore::getHighScoreKey(GameModeId mode, BoardSize board)
    {
        return static_cast<int>(mode) * 3 + static_cast<int>(board);
    }

    int ProfileStore::getApplesBalance() const
    {
        return applesBalance;
    }

    int ProfileStore::getApplesLifetime() const
    {
        return applesLifetime;
    }

    int ProfileStore::getGamesPlayed() const
    {
        return gamesPlayed;
    }

    int ProfileStore::getDeaths() const
    {
        return deaths;
    }

    int ProfileStore::getWins() const
    {
        return wins;
    }

    int ProfileStore::getHighScore(GameModeId mode, BoardSize board) const
    {
        const auto it = highScores.find(getHighScoreKey(mode, board));
        return it == highScores.end() ? 0 : it->second;
    }

    void ProfileStore::addApple()
    {
        addApples(1);
    }

    void ProfileStore::addApples(int amount)
    {
        if (amount <= 0)
        {
            return;
        }

        applesBalance += amount;
        applesLifetime += amount;
        save();
    }

    void ProfileStore::addBonusApples(int amount)
    {
        if (amount <= 0)
        {
            return;
        }

        applesBalance += amount;
        save();
    }

    bool ProfileStore::trySpendApples(int amount)
    {
        if (amount < 0 || applesBalance < amount)
        {
            return false;
        }

        applesBalance -= amount;
        save();
        return true;
    }

    void ProfileStore::incrementGamesPlayed()
    {
        ++gamesPlayed;
        save();
    }

    void ProfileStore::incrementDeaths()
    {
        ++deaths;
        save();
    }

    void ProfileStore::incrementWins()
    {
        ++wins;
        save();
    }

    void ProfileStore::updateHighScore(
        GameModeId mode,
        BoardSize board,
        int score
    )
    {
        if (score < 0)
        {
            return;
        }

        int& current = highScores[getHighScoreKey(mode, board)];

        if (score > current)
        {
            current = score;
            save();
        }
    }

    std::vector<int> ProfileStore::getUnlockedColors(ColorKind kind) const
    {
        return kind == ColorKind::Snake
            ? unlockedSnakeColors
            : unlockedMapColors;
    }

    int ProfileStore::getEquippedColor(ColorKind kind) const
    {
        return kind == ColorKind::Snake
            ? equippedSnakeColor
            : equippedMapColor;
    }

    bool ProfileStore::isColorUnlocked(ColorKind kind, int color) const
    {
        if (!isValidColor(kind, color))
        {
            return false;
        }

        const auto& colors = kind == ColorKind::Snake
            ? unlockedSnakeColors
            : unlockedMapColors;

        return std::find(
            colors.begin(),
            colors.end(),
            color
        ) != colors.end();
    }

    bool ProfileStore::unlockColor(ColorKind kind, int color)
    {
        if (!isValidColor(kind, color) || isColorUnlocked(kind, color))
        {
            return false;
        }

        auto& colors = kind == ColorKind::Snake
            ? unlockedSnakeColors
            : unlockedMapColors;

        colors.push_back(color);
        save();

        return true;
    }

    bool ProfileStore::equipColor(ColorKind kind, int color)
    {
        if (!isColorUnlocked(kind, color))
        {
            return false;
        }

        if (kind == ColorKind::Snake)
        {
            equippedSnakeColor = color;
        }
        else
        {
            equippedMapColor = color;
        }

        save();
        return true;
    }

    std::vector<Achievement> ProfileStore::getUnlockedAchievements() const
    {
        return unlockedAchievements;
    }

    bool ProfileStore::isAchievementUnlocked(Achievement achievement) const
    {
        return std::find(
            unlockedAchievements.begin(),
            unlockedAchievements.end(),
            achievement
        ) != unlockedAchievements.end();
    }

    bool ProfileStore::unlockAchievement(Achievement achievement)
    {
        if (!isValidAchievement(static_cast<int>(achievement)) ||
            isAchievementUnlocked(achievement))
        {
            return false;
        }

        unlockedAchievements.push_back(achievement);
        save();

        return true;
    }
}
