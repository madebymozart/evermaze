#pragma once

#include "axmol.h"
#include "core/GameSession.h"
#include "core/GameTypes.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace evermaze
{
class MazeGrid;

class GameScene final : public ax::Scene
{
public:
    static GameScene* create(int levelOrder);

    void update(float delta) override;

private:
    bool initWithLevel(int levelOrder);
    void buildHeader();
    void buildMaze();
    void buildInput();
    void showOnboarding();
    void dismissOnboarding();
    void showPause();
    void showFailure();
    void restartLevel();
    void resumeLevel();
    void beginLevelReveal();
    void finishLevelReveal();
    void updateActors();
    void resetTrails();
    void updateTrails(
        const ax::Vec2& playerPosition,
        const std::vector<ax::Vec2>& llurkerPositions);
    void emitTrailSegment(
        const ax::Vec2& from,
        const ax::Vec2& to,
        bool lluma);
    void addTrailParticle(const ax::Vec2& position, bool lluma);
    void updateWorldFollow();
    void handleDirection(Direction direction);
    void handleCompletion();
    [[nodiscard]] ax::Vec2 screenPoint(GridPoint point) const;
    [[nodiscard]] ax::Vec2 screenPoint(FloatPoint point) const;

    int levelOrder_{1};
    LevelDefinition level_;
    std::shared_ptr<const MazeGrid> maze_;
    std::unique_ptr<GameSession> session_;
    ax::Node* worldNode_{nullptr};
    ax::Vec2 boardOrigin_;
    ax::Vec2 cameraAnchor_;
    float cellSpacing_{1.0F};
    ax::Node* trailNode_{nullptr};
    ax::Node* playerNode_{nullptr};
    ax::Node* exitNode_{nullptr};
    std::vector<ax::Node*> llurkerNodes_;
    ax::Vec2 previousPlayerTrailPosition_;
    std::vector<ax::Vec2> previousLlurkerTrailPositions_;
    std::uint32_t trailSequence_{0};
    bool trailsInitialized_{false};
    ax::Label* timerLabel_{nullptr};
    ax::Node* onboarding_{nullptr};
    ax::Node* overlay_{nullptr};
    ax::Vec2 touchStart_;
    double accumulator_{0.0};
    bool inputEnabled_{true};
    bool transitioning_{false};
    bool failureShown_{false};
    bool levelRevealActive_{false};
};
}  // namespace evermaze
