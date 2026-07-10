#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace evermaze
{
struct GridPoint
{
    int x{0};
    int y{0};

    friend bool operator==(const GridPoint&, const GridPoint&) = default;
    friend bool operator<(const GridPoint& lhs, const GridPoint& rhs)
    {
        return lhs.y < rhs.y || (lhs.y == rhs.y && lhs.x < rhs.x);
    }
};

struct FloatPoint
{
    double x{0.0};
    double y{0.0};
};

enum class Direction : std::uint8_t
{
    none,
    up,
    right,
    down,
    left,
};

inline Direction opposite(Direction direction)
{
    switch (direction)
    {
    case Direction::up:
        return Direction::down;
    case Direction::right:
        return Direction::left;
    case Direction::down:
        return Direction::up;
    case Direction::left:
        return Direction::right;
    default:
        return Direction::none;
    }
}

inline GridPoint moved(GridPoint point, Direction direction)
{
    switch (direction)
    {
    case Direction::up:
        --point.y;
        break;
    case Direction::right:
        ++point.x;
        break;
    case Direction::down:
        ++point.y;
        break;
    case Direction::left:
        --point.x;
        break;
    default:
        break;
    }
    return point;
}

struct MotionState
{
    GridPoint cell;
    GridPoint nextCell;
    Direction direction{Direction::none};
    double progress{0.0};
};

inline FloatPoint interpolatedPosition(const MotionState& motion)
{
    return {
        static_cast<double>(motion.cell.x)
            + (static_cast<double>(motion.nextCell.x - motion.cell.x) * motion.progress),
        static_cast<double>(motion.cell.y)
            + (static_cast<double>(motion.nextCell.y - motion.cell.y) * motion.progress),
    };
}

struct LevelDefinition
{
    std::string id;
    int chapter{1};
    int order{1};
    std::string mapPath;
    GridPoint playerSpawn;
    GridPoint exit;
    std::vector<GridPoint> llurkerSpawns;
    std::int64_t twoStarMs{0};
    std::int64_t threeStarMs{0};
};

struct LevelResult
{
    std::string levelId;
    std::int64_t elapsedMs{0};
    int starsEarned{0};
    std::int64_t previousBestMs{0};
    bool isNewBest{false};
};

struct Settings
{
    bool reverseSwipe{false};
    float musicVolume{0.72F};
    float effectsVolume{0.85F};
    bool haptics{true};
    bool reducedMotion{false};

    friend bool operator==(const Settings&, const Settings&) = default;
};

struct LevelProgress
{
    std::int64_t bestTimeMs{0};
    int stars{0};
};

struct ProgressData
{
    int schemaVersion{1};
    bool tutorialComplete{false};
    int highestUnlockedLevel{1};
    std::map<std::string, LevelProgress> levels;
    Settings settings;
};
}  // namespace evermaze
