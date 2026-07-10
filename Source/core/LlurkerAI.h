#pragma once

#include "core/GameTypes.h"

#include <vector>

namespace evermaze
{
class MazeGrid;

class LlurkerAI
{
public:
    explicit LlurkerAI(double speedCellsPerSecond = 2.65);

    void reset(const std::vector<GridPoint>& spawns);
    void tick(const MazeGrid& maze, GridPoint target, double fixedDelta);

    [[nodiscard]] const std::vector<MotionState>& llurkers() const;

private:
    [[nodiscard]] Direction nextDirection(
        const MazeGrid& maze,
        GridPoint from,
        GridPoint target) const;
    static Direction directionBetween(GridPoint from, GridPoint to);

    double speedCellsPerSecond_;
    std::vector<MotionState> llurkers_;
};
}  // namespace evermaze
