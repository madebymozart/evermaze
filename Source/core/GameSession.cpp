#include "core/GameSession.h"

#include "core/MazeGrid.h"

#include <algorithm>
#include <cmath>

namespace evermaze
{
GameSession::GameSession(std::shared_ptr<const MazeGrid> maze)
    : maze_(std::move(maze))
{}

void GameSession::setMaze(std::shared_ptr<const MazeGrid> maze)
{
    maze_ = std::move(maze);
    state_ = SessionState::idle;
    level_.reset();
    result_.reset();
}

bool GameSession::start(const LevelDefinition& level)
{
    if (!maze_ || !maze_->isValid() || !maze_->isTraversable(level.playerSpawn)
        || !maze_->isTraversable(level.exit))
        return false;
    if (std::any_of(
            level.llurkerSpawns.begin(),
            level.llurkerSpawns.end(),
            [this](GridPoint point) { return !maze_->isTraversable(point); }))
        return false;
    if (maze_->shortestPath(level.playerSpawn, level.exit).empty())
        return false;

    level_ = level;
    player_ = {level.playerSpawn, level.playerSpawn, Direction::none, 0.0};
    movement_.clear();
    llurkerAI_.reset(level.llurkerSpawns);
    elapsedSeconds_ = 0.0;
    result_.reset();
    state_ = SessionState::ready;
    return true;
}

void GameSession::queueTurn(Direction direction)
{
    if (state_ != SessionState::ready && state_ != SessionState::running)
        return;
    movement_.queueTurn(direction);
    if (state_ == SessionState::ready)
        state_ = SessionState::running;
}

void GameSession::tick(double fixedDelta)
{
    if (state_ != SessionState::running || !maze_ || !level_ || fixedDelta <= 0.0)
        return;

    fixedDelta = std::min(fixedDelta, 0.25);
    elapsedSeconds_ += fixedDelta;
    const bool reachedExit = advancePlayer(fixedDelta);
    llurkerAI_.tick(*maze_, player_.cell, fixedDelta);

    if (collidesWithLlurker())
        fail();
    else if (reachedExit)
        complete();
}

void GameSession::pause()
{
    if (state_ == SessionState::running)
        state_ = SessionState::paused;
}

void GameSession::resume()
{
    if (state_ == SessionState::paused)
        state_ = SessionState::running;
}

bool GameSession::restart()
{
    return level_.has_value() && start(*level_);
}

void GameSession::setReverseSwipe(bool enabled)
{
    movement_.setReverseSwipe(enabled);
}

void GameSession::setPlayerSpeed(double cellsPerSecond)
{
    if (cellsPerSecond > 0.0)
        playerSpeedCellsPerSecond_ = cellsPerSecond;
}

SessionState GameSession::state() const
{
    return state_;
}

const LevelDefinition* GameSession::level() const
{
    return level_ ? &*level_ : nullptr;
}

const MotionState& GameSession::player() const
{
    return player_;
}

FloatPoint GameSession::playerPosition() const
{
    return interpolatedPosition(player_);
}

const std::vector<MotionState>& GameSession::llurkers() const
{
    return llurkerAI_.llurkers();
}

std::int64_t GameSession::elapsedMs() const
{
    return static_cast<std::int64_t>(std::llround(elapsedSeconds_ * 1000.0));
}

const std::optional<LevelResult>& GameSession::result() const
{
    return result_;
}

bool GameSession::advancePlayer(double fixedDelta)
{
    auto remainingDistance = playerSpeedCellsPerSecond_ * fixedDelta;
    bool reachedExit = player_.cell == level_->exit;

    while (remainingDistance > 0.0 && !reachedExit)
    {
        if (player_.direction == Direction::none)
        {
            player_.direction =
                movement_.resolveAtCell(*maze_, player_.cell, player_.direction);
            if (player_.direction == Direction::none)
                break;
            player_.nextCell = moved(player_.cell, player_.direction);
            player_.progress = 0.0;
        }

        const auto distanceToCenter = 1.0 - player_.progress;
        const auto distance = std::min(remainingDistance, distanceToCenter);
        player_.progress += distance;
        remainingDistance -= distance;

        if (player_.progress >= 1.0 - 1.0e-9)
        {
            player_.cell = player_.nextCell;
            player_.nextCell = player_.cell;
            player_.progress = 0.0;
            player_.direction =
                movement_.resolveAtCell(*maze_, player_.cell, player_.direction);
            reachedExit = player_.cell == level_->exit;
            if (!reachedExit && player_.direction != Direction::none)
                player_.nextCell = moved(player_.cell, player_.direction);
        }
    }
    return reachedExit;
}

bool GameSession::collidesWithLlurker() const
{
    const auto playerPositionValue = interpolatedPosition(player_);
    for (const auto& llurker : llurkerAI_.llurkers())
    {
        const auto enemyPosition = interpolatedPosition(llurker);
        const auto dx = playerPositionValue.x - enemyPosition.x;
        const auto dy = playerPositionValue.y - enemyPosition.y;
        if ((dx * dx + dy * dy) <= 0.1156)
            return true;
    }
    return false;
}

void GameSession::complete()
{
    const auto duration = elapsedMs();
    int stars = 1;
    if (duration <= level_->threeStarMs)
        stars = 3;
    else if (duration <= level_->twoStarMs)
        stars = 2;
    result_ = LevelResult{level_->id, duration, stars, 0, false};
    state_ = SessionState::completed;
}

void GameSession::fail()
{
    result_.reset();
    state_ = SessionState::failed;
}
}  // namespace evermaze
