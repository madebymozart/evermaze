#pragma once

#include "core/GameTypes.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace evermaze
{
class MazeGrid
{
public:
    static constexpr std::uint8_t upMask    = 1;
    static constexpr std::uint8_t rightMask = 2;
    static constexpr std::uint8_t downMask  = 4;
    static constexpr std::uint8_t leftMask  = 8;

    MazeGrid() = default;
    MazeGrid(int width, int height, std::vector<std::uint8_t> cells);

    [[nodiscard]] int width() const;
    [[nodiscard]] int height() const;
    [[nodiscard]] bool contains(GridPoint point) const;
    [[nodiscard]] bool isTraversable(GridPoint point) const;
    [[nodiscard]] bool canMove(GridPoint point, Direction direction) const;
    [[nodiscard]] std::uint8_t connections(GridPoint point) const;
    [[nodiscard]] std::vector<Direction> availableDirections(GridPoint point) const;
    [[nodiscard]] bool isJunction(GridPoint point) const;
    [[nodiscard]] std::vector<GridPoint> shortestPath(GridPoint start, GridPoint end) const;
    [[nodiscard]] bool isValid(std::string* error = nullptr) const;

private:
    [[nodiscard]] std::size_t index(GridPoint point) const;
    static std::uint8_t mask(Direction direction);

    int width_{0};
    int height_{0};
    std::vector<std::uint8_t> cells_;
};
}  // namespace evermaze
