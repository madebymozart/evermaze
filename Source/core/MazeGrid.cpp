#include "core/MazeGrid.h"

#include <algorithm>
#include <array>
#include <deque>
#include <map>

namespace evermaze
{
namespace
{
constexpr std::array<Direction, 4> directionOrder{
    Direction::up,
    Direction::right,
    Direction::down,
    Direction::left,
};
}

MazeGrid::MazeGrid(int width, int height, std::vector<std::uint8_t> cells)
    : width_(width), height_(height), cells_(std::move(cells))
{}

int MazeGrid::width() const
{
    return width_;
}

int MazeGrid::height() const
{
    return height_;
}

bool MazeGrid::contains(GridPoint point) const
{
    return point.x >= 0 && point.y >= 0 && point.x < width_ && point.y < height_;
}

bool MazeGrid::isTraversable(GridPoint point) const
{
    return contains(point) && connections(point) != 0;
}

bool MazeGrid::canMove(GridPoint point, Direction direction) const
{
    if (!contains(point) || direction == Direction::none)
        return false;
    const auto neighbor = moved(point, direction);
    return contains(neighbor) && (connections(point) & mask(direction)) != 0
           && (connections(neighbor) & mask(opposite(direction))) != 0;
}

std::uint8_t MazeGrid::connections(GridPoint point) const
{
    return contains(point) ? cells_[index(point)] : 0;
}

std::vector<Direction> MazeGrid::availableDirections(GridPoint point) const
{
    std::vector<Direction> result;
    for (const auto direction : directionOrder)
    {
        if (canMove(point, direction))
            result.push_back(direction);
    }
    return result;
}

bool MazeGrid::isJunction(GridPoint point) const
{
    return availableDirections(point).size() >= 3;
}

std::vector<GridPoint> MazeGrid::shortestPath(GridPoint start, GridPoint end) const
{
    if (!isTraversable(start) || !isTraversable(end))
        return {};

    std::deque<GridPoint> queue{start};
    std::map<GridPoint, GridPoint> previous;
    previous.emplace(start, start);

    while (!queue.empty())
    {
        const auto point = queue.front();
        queue.pop_front();
        if (point == end)
            break;

        for (const auto direction : directionOrder)
        {
            if (!canMove(point, direction))
                continue;
            const auto neighbor = moved(point, direction);
            if (previous.emplace(neighbor, point).second)
                queue.push_back(neighbor);
        }
    }

    if (!previous.contains(end))
        return {};

    std::vector<GridPoint> result;
    for (auto point = end;; point = previous.at(point))
    {
        result.push_back(point);
        if (point == start)
            break;
    }
    std::reverse(result.begin(), result.end());
    return result;
}

bool MazeGrid::isValid(std::string* error) const
{
    const auto fail = [error](std::string message) {
        if (error)
            *error = std::move(message);
        return false;
    };
    if (width_ <= 0 || height_ <= 0)
        return fail("maze dimensions must be positive");
    if (cells_.size() != static_cast<std::size_t>(width_ * height_))
        return fail("maze cell count does not match dimensions");

    bool foundTraversable = false;
    for (int y = 0; y < height_; ++y)
    {
        for (int x = 0; x < width_; ++x)
        {
            const GridPoint point{x, y};
            const auto value = connections(point);
            if ((value & 0xF0U) != 0)
                return fail("maze contains an unsupported connection bit");
            foundTraversable = foundTraversable || value != 0;
            for (const auto direction : directionOrder)
            {
                if ((value & mask(direction)) == 0)
                    continue;
                const auto neighbor = moved(point, direction);
                if (!contains(neighbor)
                    || (connections(neighbor) & mask(opposite(direction))) == 0)
                    return fail("maze contains a non-reciprocal connection");
            }
        }
    }
    return foundTraversable || fail("maze contains no traversable cells");
}

std::size_t MazeGrid::index(GridPoint point) const
{
    return static_cast<std::size_t>(point.y * width_ + point.x);
}

std::uint8_t MazeGrid::mask(Direction direction)
{
    switch (direction)
    {
    case Direction::up:
        return upMask;
    case Direction::right:
        return rightMask;
    case Direction::down:
        return downMask;
    case Direction::left:
        return leftMask;
    default:
        return 0;
    }
}
}  // namespace evermaze
