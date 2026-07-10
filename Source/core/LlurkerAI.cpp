#include "core/LlurkerAI.h"

#include "core/MazeGrid.h"

#include <algorithm>

namespace evermaze
{
LlurkerAI::LlurkerAI(double speedCellsPerSecond)
    : speedCellsPerSecond_(speedCellsPerSecond)
{}

void LlurkerAI::reset(const std::vector<GridPoint>& spawns)
{
    llurkers_.clear();
    llurkers_.reserve(spawns.size());
    for (const auto spawn : spawns)
        llurkers_.push_back({spawn, spawn, Direction::none, 0.0});
}

void LlurkerAI::tick(const MazeGrid& maze, GridPoint target, double fixedDelta)
{
    if (fixedDelta <= 0.0 || speedCellsPerSecond_ <= 0.0)
        return;

    for (auto& llurker : llurkers_)
    {
        auto remainingDistance = speedCellsPerSecond_ * fixedDelta;
        while (remainingDistance > 0.0)
        {
            if (llurker.direction == Direction::none)
            {
                llurker.direction = nextDirection(maze, llurker.cell, target);
                if (llurker.direction == Direction::none)
                    break;
                llurker.nextCell = moved(llurker.cell, llurker.direction);
                llurker.progress = 0.0;
            }

            const auto distanceToCenter = 1.0 - llurker.progress;
            const auto distance = std::min(remainingDistance, distanceToCenter);
            llurker.progress += distance;
            remainingDistance -= distance;

            if (llurker.progress >= 1.0 - 1.0e-9)
            {
                llurker.cell = llurker.nextCell;
                llurker.nextCell = llurker.cell;
                llurker.progress = 0.0;
                llurker.direction = Direction::none;
            }
        }
    }
}

const std::vector<MotionState>& LlurkerAI::llurkers() const
{
    return llurkers_;
}

Direction LlurkerAI::nextDirection(
    const MazeGrid& maze,
    GridPoint from,
    GridPoint target) const
{
    const auto path = maze.shortestPath(from, target);
    return path.size() >= 2 ? directionBetween(path[0], path[1]) : Direction::none;
}

Direction LlurkerAI::directionBetween(GridPoint from, GridPoint to)
{
    if (to.x == from.x && to.y == from.y - 1)
        return Direction::up;
    if (to.x == from.x + 1 && to.y == from.y)
        return Direction::right;
    if (to.x == from.x && to.y == from.y + 1)
        return Direction::down;
    if (to.x == from.x - 1 && to.y == from.y)
        return Direction::left;
    return Direction::none;
}
}  // namespace evermaze
