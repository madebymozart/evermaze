#include "core/MovementController.h"

#include "core/MazeGrid.h"

namespace evermaze
{
void MovementController::queueTurn(Direction direction)
{
    if (direction == Direction::none)
        return;
    bufferedTurn_ = reverseSwipe_ ? opposite(direction) : direction;
}

void MovementController::clear()
{
    bufferedTurn_.reset();
}

void MovementController::setReverseSwipe(bool enabled)
{
    reverseSwipe_ = enabled;
}

std::optional<Direction> MovementController::bufferedTurn() const
{
    return bufferedTurn_;
}

Direction MovementController::resolveAtCell(
    const MazeGrid& maze,
    GridPoint cell,
    Direction currentDirection)
{
    if (bufferedTurn_ && maze.canMove(cell, *bufferedTurn_))
    {
        const auto selected = *bufferedTurn_;
        bufferedTurn_.reset();
        return selected;
    }
    if (maze.canMove(cell, currentDirection))
        return currentDirection;
    return Direction::none;
}
}  // namespace evermaze
