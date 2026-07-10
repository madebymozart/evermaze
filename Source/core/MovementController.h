#pragma once

#include "core/GameTypes.h"

#include <optional>

namespace evermaze
{
class MazeGrid;

class MovementController
{
public:
    void queueTurn(Direction direction);
    void clear();
    void setReverseSwipe(bool enabled);

    [[nodiscard]] std::optional<Direction> bufferedTurn() const;
    [[nodiscard]] Direction resolveAtCell(
        const MazeGrid& maze,
        GridPoint cell,
        Direction currentDirection);

private:
    bool reverseSwipe_{false};
    std::optional<Direction> bufferedTurn_;
};
}  // namespace evermaze
