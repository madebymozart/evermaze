#pragma once

#include "core/GameTypes.h"
#include "core/LlurkerAI.h"
#include "core/MovementController.h"

#include <memory>
#include <optional>

namespace evermaze
{
class MazeGrid;

enum class SessionState
{
    idle,
    ready,
    running,
    paused,
    failed,
    completed,
};

class GameSession
{
public:
    static constexpr double fixedStep = 1.0 / 60.0;

    explicit GameSession(std::shared_ptr<const MazeGrid> maze = {});

    void setMaze(std::shared_ptr<const MazeGrid> maze);
    bool start(const LevelDefinition& level);
    void queueTurn(Direction direction);
    void tick(double fixedDelta);
    void pause();
    void resume();
    bool restart();

    void setReverseSwipe(bool enabled);
    void setPlayerSpeed(double cellsPerSecond);

    [[nodiscard]] SessionState state() const;
    [[nodiscard]] const LevelDefinition* level() const;
    [[nodiscard]] const MotionState& player() const;
    [[nodiscard]] FloatPoint playerPosition() const;
    [[nodiscard]] const std::vector<MotionState>& llurkers() const;
    [[nodiscard]] std::int64_t elapsedMs() const;
    [[nodiscard]] const std::optional<LevelResult>& result() const;

private:
    bool advancePlayer(double fixedDelta);
    bool collidesWithLlurker() const;
    void complete();
    void fail();

    std::shared_ptr<const MazeGrid> maze_;
    std::optional<LevelDefinition> level_;
    SessionState state_{SessionState::idle};
    MotionState player_;
    MovementController movement_;
    LlurkerAI llurkerAI_;
    double playerSpeedCellsPerSecond_{5.5};
    double elapsedSeconds_{0.0};
    std::optional<LevelResult> result_;
};
}  // namespace evermaze
