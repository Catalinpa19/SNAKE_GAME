#pragma once

namespace SnakeLogic
{
    enum class Direction
    {
        Up,
        Down,
        Left,
        Right
    };

    enum class GameState
    {
        Ready,
        Running,
        Paused,
        GameOver
    };

    enum class GameModeId
    {
        Classic
    };

    enum class BoardSize
    {
        Small,
        Medium,
        Large
    };

    enum class GameSpeed
    {
        Slow,
        Normal,
        Fast
    };

    enum class SnakeColor
    {
        Blue,
        LightBlue,
        Purple,
        Pink,
        Red,
        Orange,
        Yellow,
        Green,
        Black,
        White
    };

    enum class MapColor
    {
        Sand,
        Clay,
        Copper,
        Burgundy,
        Mauve,
        Night,
        Slate,
        Ash,
        Charcoal,
        Bone
    };

    enum class Achievement
    {
        Eat1,
        Eat3,
        Eat5,
        Eat10,
        Eat25,
        Eat50,
        Eat100,
        Die1,
        Die5,
        Die25,
        Win1,
        Win5,
        Win10
    };

    enum class ColorKind
    {
        Snake,
        Map
    };

    enum class ColorSource
    {
        Default,
        Achievement,
        Shop
    };
}