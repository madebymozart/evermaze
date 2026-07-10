#include "scenes/GameScene.h"

#include "app/GameContext.h"
#include "core/MazeGrid.h"
#include "platform/Device.h"
#include "scenes/SceneRouter.h"
#include "ui/LuminousStyle.h"
#include "ui/SettingsOverlay.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace
{
ax::ParticleSystemQuad* originalEmitter(std::string_view path)
{
    auto* emitter = ax::ParticleSystemQuad::create(path);
    if (!emitter)
        return nullptr;
    emitter->setPosition(ax::Vec2::ZERO);
    emitter->setSourcePosition(ax::Vec2::ZERO);
    emitter->setPositionType(ax::ParticleSystem::PositionType::RELATIVE);
    emitter->setCascadeOpacityEnabled(true);
    emitter->setOpacityModifyRGB(true);
    return emitter;
}

std::string originalTmxPath(int levelOrder)
{
    return "original/maps/escape/escape-"
        + (levelOrder < 10 ? std::string("0") : std::string())
        + std::to_string(levelOrder) + ".tmx";
}

void addReducedMotionLluma(ax::Node* parent)
{
    auto* shape = ax::DrawNode::create();
    shape->drawSolidCircle(ax::Vec2::ZERO, 17.0F, 0.0F, 28, ax::Color4F::WHITE);
    parent->addChild(shape);
}

void addReducedMotionLlurker(ax::Node* parent)
{
    auto* shape = ax::DrawNode::create();
    shape->drawSolidCircle(
        ax::Vec2::ZERO,
        18.0F,
        0.0F,
        28,
        ax::Color4F(0.574F, 0.574F, 0.574F, 1.0F));
    parent->addChild(shape);
}

void addReducedMotionExit(ax::Node* parent)
{
    auto* shape = ax::DrawNode::create();
    shape->drawCircle(
        ax::Vec2::ZERO,
        36.0F,
        0.0F,
        36,
        false,
        ax::Color4F::WHITE,
        4.0F);
    parent->addChild(shape);
}

void positionActor(ax::Node* actor, const ax::Vec2& position)
{
    if (auto* emitter = dynamic_cast<ax::ParticleSystemQuad*>(actor))
    {
        // Keep the particle system fixed in maze coordinates and move its
        // emission source. Axmol can then retain every living particle at its
        // birth position while the source advances, reproducing the original
        // Cocos2d-x trail even while the camera follows the actor's parent.
        emitter->setSourcePosition(position);
        return;
    }
    actor->setPosition(position);
}
}  // namespace

namespace evermaze
{
GameScene* GameScene::create(int levelOrder)
{
    auto* scene = new GameScene();
    if (scene && scene->initWithLevel(levelOrder))
    {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

bool GameScene::initWithLevel(int levelOrder)
{
    if (!Scene::init())
        return false;
    levelOrder_ = levelOrder;
    const auto* definition =
        GameContext::instance().campaign().levelAtOrder(levelOrder);
    if (!definition)
        return false;
    level_ = *definition;
    maze_ = GameContext::instance().campaign().loadMaze(level_);
    if (!maze_)
        return false;

    session_ = std::make_unique<GameSession>(maze_);
    session_->setReverseSwipe(
        GameContext::instance().progress().data().settings.reverseSwipe);
    if (!session_->start(level_))
        return false;

    ui::addBackdrop(this);
    buildHeader();
    buildMaze();
    buildInput();
    updateActors();
    beginLevelReveal();
    scheduleUpdate();
    return true;
}

void GameScene::buildHeader()
{
    const auto safe = ui::safeArea();
    auto* levelLabel = ui::label(
        "CHAPTER " + std::to_string(level_.chapter) + "  ·  "
            + (levelOrder_ < 10 ? std::string("0") : std::string())
            + std::to_string(levelOrder_),
        15.0F,
        ui::muted,
        true);
    levelLabel->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE_LEFT);
    levelLabel->setPosition(safe.getMinX() + 28.0F, safe.getMaxY() - 48.0F);
    addChild(levelLabel, 20);

    timerLabel_ = ui::label("0.00", 28.0F, ui::white, true);
    timerLabel_->setPosition(safe.getMidX(), safe.getMaxY() - 48.0F);
    addChild(timerLabel_, 20);

    auto* menu = ax::Menu::create();
    menu->setPosition(ax::Vec2::ZERO);
    auto* pause = ui::button(
        "PAUSE",
        {105.0F, 46.0F},
        [this](ax::Object*) { showPause(); },
        ui::tealMuted);
    pause->setPosition(safe.getMaxX() - 78.0F, safe.getMaxY() - 48.0F);
    menu->addChild(pause);
    addChild(menu, 20);
}

void GameScene::buildMaze()
{
    const auto safe = ui::safeArea();
    // The original maps and movement code used 108-point tiles. Keep that
    // authored scale and move the world around the Lluma instead of shrinking
    // every maze to fit the display.
    cellSpacing_ = 108.0F;
    boardOrigin_ = ax::Vec2::ZERO;
    cameraAnchor_ = {safe.getMidX(), safe.getMidY()};
    worldNode_ = ax::Node::create();
    worldNode_->setName("world");
    addChild(worldNode_, 1);

    // Keep trail particles in maze coordinates, underneath the actors but
    // above the authored tile map. This deliberately does not depend on
    // ParticleSystem position-mode behavior, which differs between the old
    // Cocos2d-x renderer and Axmol's modern backends.
    trailNode_ = ax::Node::create();
    trailNode_->setName("legacy-trails");
    worldNode_->addChild(trailNode_, 6);

    auto* tileMap = ax::TMXTiledMap::create(originalTmxPath(levelOrder_));
    if (tileMap)
    {
        // The authored spawn layer is navigation metadata. Most historical
        // files predate Tiled consistently persisting visible="0", so enforce
        // the original runtime behavior here and render only ui_layer.
        if (auto* spawnLayer = tileMap->getLayer("spawn_layer"))
            spawnLayer->setVisible(false);
        tileMap->setPosition(
            -cellSpacing_ * 0.5F,
            -(static_cast<float>(maze_->height()) - 0.5F) * cellSpacing_);
        tileMap->setCascadeOpacityEnabled(true);
        worldNode_->addChild(tileMap, 1);
    }
    else
    {
        AXLOGE("Unable to load original TMX for level {}", levelOrder_);
        auto* geometry = ax::DrawNode::create();
        const auto radius = 4.6F;
        for (int y = 0; y < maze_->height(); ++y)
        {
            for (int x = 0; x < maze_->width(); ++x)
            {
                const GridPoint point{x, y};
                if (maze_->canMove(point, Direction::right))
                    geometry->drawSegment(
                        screenPoint(point),
                        screenPoint(moved(point, Direction::right)),
                        radius,
                        ax::Color4F::WHITE);
                if (maze_->canMove(point, Direction::down))
                    geometry->drawSegment(
                        screenPoint(point),
                        screenPoint(moved(point, Direction::down)),
                        radius,
                        ax::Color4F::WHITE);
            }
        }
        worldNode_->addChild(geometry, 1);
    }

    exitNode_ = ax::Node::create();
    exitNode_->setPosition(screenPoint(level_.exit));
    worldNode_->addChild(exitNode_, 4);

    llurkerNodes_.clear();
    if (GameContext::instance().progress().data().settings.reducedMotion)
    {
        playerNode_ = ax::Node::create();
        playerNode_->setName("lluma");
        worldNode_->addChild(playerNode_, 8);
        addReducedMotionExit(exitNode_);
        addReducedMotionLluma(playerNode_);
        for (std::size_t index = 0; index < level_.llurkerSpawns.size(); ++index)
        {
            auto* llurker = ax::Node::create();
            llurker->setName("llurker-" + std::to_string(index));
            worldNode_->addChild(llurker, 7);
            llurkerNodes_.push_back(llurker);
            addReducedMotionLlurker(llurker);
        }
        return;
    }

    if (auto* outer = originalEmitter("original/particles/game_exit.plist"))
        exitNode_->addChild(outer);
    if (auto* inner = originalEmitter("original/particles/game_exit_inner.plist"))
        exitNode_->addChild(inner);
    // The historical actors inherited ParticleSystemQuad directly. Keep the
    // emitter as the gameplay node; updateActors advances its source position
    // so living particles remain in maze space and form the signature trail.
    playerNode_ = originalEmitter("original/particles/ivory.plist");
    if (!playerNode_)
    {
        playerNode_ = ax::Node::create();
        addReducedMotionLluma(playerNode_);
    }
    playerNode_->setName("lluma");
    worldNode_->addChild(playerNode_, 8);

    for (std::size_t index = 0; index < level_.llurkerSpawns.size(); ++index)
    {
        ax::Node* llurker = originalEmitter("original/particles/ximois.plist");
        if (!llurker)
        {
            llurker = ax::Node::create();
            addReducedMotionLlurker(llurker);
        }
        llurker->setName("llurker-" + std::to_string(index));
        worldNode_->addChild(llurker, 7);
        llurkerNodes_.push_back(llurker);
    }
}

void GameScene::buildInput()
{
    auto* touch = ax::EventListenerTouchOneByOne::create();
    touch->onTouchBegan = [this](ax::Touch* value, ax::Event*) {
        if (!inputEnabled_)
            return false;
        touchStart_ = value->getLocation();
        return true;
    };
    touch->onTouchEnded = [this](ax::Touch* value, ax::Event*) {
        if (!inputEnabled_)
            return;
        const auto delta = value->getLocation() - touchStart_;
        if (delta.length() < 24.0F)
            return;
        if (std::abs(delta.x) > std::abs(delta.y))
            handleDirection(delta.x > 0.0F ? Direction::right : Direction::left);
        else
            handleDirection(delta.y > 0.0F ? Direction::up : Direction::down);
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(touch, this);

    auto* keyboard = ax::EventListenerKeyboard::create();
    keyboard->onKeyPressed = [this](ax::EventKeyboard::KeyCode key, ax::Event*) {
        using Key = ax::EventKeyboard::KeyCode;
        switch (key)
        {
        case Key::KEY_UP_ARROW:
        case Key::KEY_W:
            handleDirection(Direction::up);
            break;
        case Key::KEY_RIGHT_ARROW:
        case Key::KEY_D:
            handleDirection(Direction::right);
            break;
        case Key::KEY_DOWN_ARROW:
        case Key::KEY_S:
            handleDirection(Direction::down);
            break;
        case Key::KEY_LEFT_ARROW:
        case Key::KEY_A:
            handleDirection(Direction::left);
            break;
        case Key::KEY_ESCAPE:
            showPause();
            break;
        case Key::KEY_R:
            restartLevel();
            break;
        default:
            break;
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keyboard, this);
}

void GameScene::showOnboarding()
{
    const auto safe = ui::safeArea();
    onboarding_ = ax::Node::create();
    auto* panelNode = ax::DrawNode::create();
    const ax::Vec2 start{safe.getMinX() + 34.0F, safe.getMinY() + 32.0F};
    const ax::Vec2 end{safe.getMaxX() - 34.0F, safe.getMinY() + 132.0F};
    panelNode->drawSolidRect(start, end, ax::Color4F(ui::panel.r, ui::panel.g, ui::panel.b, 0.97F));
    panelNode->drawRect(start, end, ax::Color4F(ui::teal.r, ui::teal.g, ui::teal.b, 0.46F), 1.5F);
    onboarding_->addChild(panelNode);
    auto* title = ui::label("SWIPE TO MOVE", 19.0F, ui::white, true);
    title->setPosition(safe.getMidX(), safe.getMinY() + 101.0F);
    onboarding_->addChild(title);
    auto* body = ui::label(
        "The Lluma keeps moving. Swipe early to buffer your next turn.",
        14.0F,
        ui::muted);
    body->setDimensions(safe.size.width - 100.0F, 42.0F);
    body->setAlignment(ax::TextHAlignment::CENTER);
    body->setPosition(safe.getMidX(), safe.getMinY() + 61.0F);
    onboarding_->addChild(body);
    addChild(onboarding_, 30);
}

void GameScene::dismissOnboarding()
{
    if (!onboarding_)
        return;
    GameContext::instance().progress().setTutorialComplete(true);
    onboarding_->removeFromParent();
    onboarding_ = nullptr;
}

void GameScene::showPause()
{
    if (!session_ || (session_->state() != SessionState::running
                      && session_->state() != SessionState::ready)
        || overlay_ || levelRevealActive_)
        return;
    session_->pause();
    inputEnabled_ = false;
    const auto safe = ui::safeArea();
    overlay_ = ax::LayerColor::create(ax::Color4B(2, 7, 15, 238));
    addChild(overlay_, 200);
    auto* title = ui::label("PAUSED", 42.0F, ui::white, true);
    title->setPosition(safe.getMidX(), safe.getMidY() + 210.0F);
    overlay_->addChild(title);

    auto* menu = ax::Menu::create();
    menu->setPosition(ax::Vec2::ZERO);
    overlay_->addChild(menu);
    const auto width = std::min(460.0F, safe.size.width - 90.0F);
    const ax::Size size{width, 64.0F};
    std::vector<ax::MenuItem*> items{
        ui::button("RESUME", size, [this](ax::Object*) { resumeLevel(); }),
        ui::button("RESTART", size, [this](ax::Object*) { restartLevel(); }, ui::violet),
        ui::button(
            "SETTINGS",
            size,
            [this](ax::Object*) { addChild(SettingsOverlay::create(), 300); },
            ui::tealMuted),
        ui::button(
            "CHAPTERS",
            size,
            [](ax::Object*) { SceneRouter::showCampaign(); },
            ui::tealMuted),
    };
    for (std::size_t index = 0; index < items.size(); ++index)
    {
        items[index]->setPosition(
            safe.getMidX(),
            safe.getMidY() + 95.0F - static_cast<float>(index) * 84.0F);
        menu->addChild(items[index]);
    }
}

void GameScene::showFailure()
{
    if (failureShown_ || overlay_)
        return;
    failureShown_ = true;
    inputEnabled_ = false;
    const auto safe = ui::safeArea();
    overlay_ = ax::LayerColor::create(ax::Color4B(12, 4, 19, 240));
    addChild(overlay_, 200);
    auto* title = ui::label("THE LLURKER FOUND YOU", 31.0F, ui::white, true);
    title->setPosition(safe.getMidX(), safe.getMidY() + 135.0F);
    title->setDimensions(safe.size.width - 70.0F, 80.0F);
    title->setAlignment(ax::TextHAlignment::CENTER);
    overlay_->addChild(title);
    auto* hint = ui::label(
        "Reverse at a cell center or buffer a turn before the next junction.",
        15.0F,
        ui::muted);
    hint->setDimensions(safe.size.width - 100.0F, 70.0F);
    hint->setAlignment(ax::TextHAlignment::CENTER);
    hint->setPosition(safe.getMidX(), safe.getMidY() + 65.0F);
    overlay_->addChild(hint);

    auto* menu = ax::Menu::create();
    menu->setPosition(ax::Vec2::ZERO);
    overlay_->addChild(menu);
    const auto width = std::min(430.0F, safe.size.width - 90.0F);
    auto* retry = ui::button(
        "TRY AGAIN",
        {width, 66.0F},
        [this](ax::Object*) { restartLevel(); },
        ui::danger);
    retry->setPosition(safe.getMidX(), safe.getMidY() - 45.0F);
    menu->addChild(retry);
    auto* campaign = ui::button(
        "CHAPTERS",
        {width, 60.0F},
        [](ax::Object*) { SceneRouter::showCampaign(); },
        ui::tealMuted);
    campaign->setPosition(safe.getMidX(), safe.getMidY() - 130.0F);
    menu->addChild(campaign);
}

void GameScene::restartLevel()
{
    if (!session_ || !session_->restart())
        return;
    if (overlay_)
        overlay_->removeFromParent();
    overlay_ = nullptr;
    accumulator_ = 0.0;
    inputEnabled_ = true;
    transitioning_ = false;
    failureShown_ = false;
    resetTrails();
    session_->setReverseSwipe(
        GameContext::instance().progress().data().settings.reverseSwipe);
    updateActors();
}

void GameScene::resumeLevel()
{
    if (overlay_)
        overlay_->removeFromParent();
    overlay_ = nullptr;
    session_->setReverseSwipe(
        GameContext::instance().progress().data().settings.reverseSwipe);
    session_->resume();
    inputEnabled_ = true;
}

void GameScene::beginLevelReveal()
{
    if (!worldNode_ || !session_)
        return;

    inputEnabled_ = false;
    levelRevealActive_ = true;
    worldNode_->stopAllActions();
    playerNode_->stopAllActions();
    playerNode_->setVisible(false);

    const auto playerWorldPosition =
        cameraAnchor_ - screenPoint(session_->playerPosition());
    const auto exitWorldPosition = cameraAnchor_ - screenPoint(level_.exit);
    // The first rendered frame establishes the objective. The Lluma remains
    // hidden until the camera has crossed the maze and reached its spawn.
    worldNode_->setPosition(exitWorldPosition);

    const auto settings = GameContext::instance().progress().data().settings;
    if (settings.reducedMotion)
    {
        // Preserve the exit-to-spawn story without sweeping the entire maze
        // across the screen when Reduced Motion is enabled.
        worldNode_->runAction(ax::Sequence::create(
            ax::DelayTime::create(0.85F),
            ax::CallFunc::create([this, playerWorldPosition] {
                worldNode_->setPosition(playerWorldPosition);
                finishLevelReveal();
            }),
            nullptr));
        return;
    }

    // Retain the historical portal hold, return duration, and easing while
    // starting on the objective instead of first showing the spawn. Crossing
    // the maze from exit to Lluma also communicates the level's scale.
    auto* panToPlayer = ax::EaseInOut::create(
        ax::MoveTo::create(1.25F, playerWorldPosition),
        3.5F);
    worldNode_->runAction(ax::Sequence::create(
        ax::DelayTime::create(2.5F),
        panToPlayer,
        ax::CallFunc::create([this] { finishLevelReveal(); }),
        nullptr));
}

void GameScene::finishLevelReveal()
{
    levelRevealActive_ = false;
    updateWorldFollow();
    if (auto* emitter = dynamic_cast<ax::ParticleSystemQuad*>(playerNode_))
        emitter->resetSystem();
    playerNode_->setVisible(true);
    inputEnabled_ = true;

    if (levelOrder_ == 1
        && !GameContext::instance().progress().data().tutorialComplete)
        showOnboarding();
}

void GameScene::update(float delta)
{
    if (!session_)
        return;
    if (session_->state() == SessionState::running)
    {
        accumulator_ += std::min(0.1, static_cast<double>(delta));
        while (accumulator_ + 1.0e-12 >= GameSession::fixedStep
               && session_->state() == SessionState::running)
        {
            session_->tick(GameSession::fixedStep);
            accumulator_ -= GameSession::fixedStep;
        }
    }
    timerLabel_->setString(ui::formatTime(session_->elapsedMs()));
    updateActors();

    if (session_->state() == SessionState::failed)
    {
        const auto settings = GameContext::instance().progress().data().settings;
        if (!failureShown_)
            GameContext::instance().playEffect("audio/fail.ogg");
        if (!failureShown_ && settings.haptics)
            ax::Device::notificationOccurred(
                ax::Device::NotificationFeedbackTypeError);
        showFailure();
    }
    else if (session_->state() == SessionState::completed)
    {
        handleCompletion();
    }
}

void GameScene::updateActors()
{
    const auto playerPosition = screenPoint(session_->playerPosition());
    positionActor(playerNode_, playerPosition);
    const auto& enemies = session_->llurkers();
    std::vector<ax::Vec2> llurkerPositions;
    llurkerPositions.reserve(std::min(llurkerNodes_.size(), enemies.size()));
    for (std::size_t index = 0; index < llurkerNodes_.size() && index < enemies.size(); ++index)
    {
        const auto position = screenPoint(interpolatedPosition(enemies[index]));
        positionActor(llurkerNodes_[index], position);
        llurkerPositions.push_back(position);
    }
    updateTrails(playerPosition, llurkerPositions);
    updateWorldFollow();
}

void GameScene::resetTrails()
{
    if (trailNode_)
        trailNode_->removeAllChildren();
    previousLlurkerTrailPositions_.clear();
    trailsInitialized_ = false;
    trailSequence_ = 0;
}

void GameScene::updateTrails(
    const ax::Vec2& playerPosition,
    const std::vector<ax::Vec2>& llurkerPositions)
{
    if (!trailNode_)
        return;

    const auto settings = GameContext::instance().progress().data().settings;
    if (settings.reducedMotion)
    {
        resetTrails();
        return;
    }

    if (!trailsInitialized_
        || previousLlurkerTrailPositions_.size() != llurkerPositions.size())
    {
        previousPlayerTrailPosition_ = playerPosition;
        previousLlurkerTrailPositions_ = llurkerPositions;
        trailsInitialized_ = true;
        return;
    }

    // Trails are motion, not an idle aura: seed positions while waiting and
    // only leave particles once the deterministic simulation is advancing.
    if (session_->state() == SessionState::running)
    {
        emitTrailSegment(previousPlayerTrailPosition_, playerPosition, true);
        for (std::size_t index = 0; index < llurkerPositions.size(); ++index)
            emitTrailSegment(
                previousLlurkerTrailPositions_[index],
                llurkerPositions[index],
                false);
    }

    previousPlayerTrailPosition_ = playerPosition;
    previousLlurkerTrailPositions_ = llurkerPositions;
}

void GameScene::emitTrailSegment(
    const ax::Vec2& from,
    const ax::Vec2& to,
    bool lluma)
{
    const auto delta = to - from;
    const auto distance = delta.length();
    if (distance < 0.25F)
        return;

    // Sampling in world-space distance makes the trail density independent
    // of the display refresh rate. The endpoint is excluded because the live
    // historical emitter already supplies the bright actor core there.
    const auto spacing = lluma ? 7.5F : 10.0F;
    const auto count = std::max(1, static_cast<int>(std::ceil(distance / spacing)));
    for (int sample = 0; sample < count; ++sample)
    {
        const auto amount = static_cast<float>(sample) / static_cast<float>(count);
        addTrailParticle(from + delta * amount, lluma);
    }
}

void GameScene::addTrailParticle(const ax::Vec2& position, bool lluma)
{
    if (!trailNode_)
        return;

    auto* particle = ax::Sprite::create(
        lluma ? "original/particles/ivory.png"
              : "original/particles/ximois.png");
    if (!particle)
        return;

    // These values reproduce the archived particle systems' identity: white,
    // highly variable Lluma motes lasting about a second and tighter grey-
    // violet Llurker motes lasting roughly 0.7 seconds. A fixed pattern keeps
    // the presentation repeatable while retaining the original organic look.
    static constexpr float llumaSizes[] = {
        18.0F, 31.0F, 24.0F, 39.0F, 27.0F, 34.0F, 21.0F, 43.0F};
    static constexpr float llurkerSizes[] = {
        29.0F, 36.0F, 32.0F, 40.0F, 34.0F, 27.0F};
    const auto sequence = trailSequence_++;
    const auto size = lluma
        ? llumaSizes[sequence % std::size(llumaSizes)]
        : llurkerSizes[sequence % std::size(llurkerSizes)];
    const auto lifetime = lluma
        ? 0.90F + 0.08F * static_cast<float>(sequence % 5)
        : 0.66F + 0.04F * static_cast<float>(sequence % 4);
    const auto startScale = size / particle->getContentSize().width;

    particle->setPosition(position);
    particle->setScale(startScale);
    particle->setColor(
        lluma ? ax::Color3B::WHITE : ax::Color3B(146, 132, 164));
    particle->setOpacity(lluma ? 232 : 210);
    particle->setBlendFunc(ax::BlendFunc::ADDITIVE);
    trailNode_->addChild(particle);

    auto* fade = ax::FadeOut::create(lifetime);
    auto* shrink = ax::ScaleTo::create(
        lifetime,
        startScale * (lluma ? 0.06F : 0.38F));
    particle->runAction(ax::Sequence::create(
        ax::Spawn::create(fade, shrink, nullptr),
        ax::RemoveSelf::create(),
        nullptr));
}

void GameScene::updateWorldFollow()
{
    if (!worldNode_ || !session_ || levelRevealActive_)
        return;
    worldNode_->setPosition(cameraAnchor_ - screenPoint(session_->playerPosition()));
}

void GameScene::handleDirection(Direction direction)
{
    if (!inputEnabled_ || !session_)
        return;
    dismissOnboarding();
    session_->queueTurn(direction);
    GameContext::instance().playEffect("audio/turn.ogg");
}

void GameScene::handleCompletion()
{
    if (transitioning_ || !session_->result())
        return;
    transitioning_ = true;
    inputEnabled_ = false;
    GameContext::instance().playEffect("audio/complete.ogg");
    auto result = GameContext::instance().recordCompletion(
        *session_->result(),
        levelOrder_);
    if (GameContext::instance().progress().data().settings.haptics)
        ax::Device::notificationOccurred(
            ax::Device::NotificationFeedbackTypeSuccess);
    scheduleOnce(
        [result = std::move(result), order = levelOrder_](float) mutable {
            SceneRouter::showResults(std::move(result), order);
        },
        0.38F,
        "show-results");
}

ax::Vec2 GameScene::screenPoint(GridPoint point) const
{
    return {
        boardOrigin_.x + static_cast<float>(point.x) * cellSpacing_,
        boardOrigin_.y - static_cast<float>(point.y) * cellSpacing_,
    };
}

ax::Vec2 GameScene::screenPoint(FloatPoint point) const
{
    return {
        boardOrigin_.x + static_cast<float>(point.x) * cellSpacing_,
        boardOrigin_.y - static_cast<float>(point.y) * cellSpacing_,
    };
}
}  // namespace evermaze
