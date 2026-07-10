#include "scenes/ResultsScene.h"

#include "app/GameContext.h"
#include "scenes/SceneRouter.h"
#include "ui/LuminousStyle.h"

#include <algorithm>
#include <string>
#include <utility>

namespace evermaze
{
ResultsScene* ResultsScene::create(LevelResult result, int levelOrder)
{
    auto* scene = new ResultsScene();
    if (scene && scene->initWithResult(std::move(result), levelOrder))
    {
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

bool ResultsScene::initWithResult(LevelResult result, int levelOrder)
{
    if (!Scene::init())
        return false;
    result_ = std::move(result);
    levelOrder_ = levelOrder;
    ui::addBackdrop(this);
    const auto safe = ui::safeArea();

    auto* mark = ui::image(
        "original/ui/asset_levels_escape.png",
        std::min(150.0F, safe.size.width * 0.26F));
    mark->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE);
    mark->setPosition(safe.getMidX(), safe.getMaxY() - 185.0F);
    addChild(mark);

    auto* title = ui::label("LABYRINTH CLEARED", 34.0F, ui::white, true);
    title->setAdditionalKerning(3.0F);
    title->setPosition(safe.getMidX(), safe.getMaxY() - 285.0F);
    title->setDimensions(safe.size.width - 60.0F, 64.0F);
    title->setAlignment(ax::TextHAlignment::CENTER);
    addChild(title);

    auto* stars = ui::starMeter(result_.starsEarned, 205.0F);
    stars->setPosition(safe.getMidX(), safe.getMaxY() - 370.0F);
    addChild(stars);

    auto* timeTitle = ui::label("TIME", 14.0F, ui::muted, true);
    timeTitle->setAdditionalKerning(3.0F);
    timeTitle->setPosition(safe.getMidX(), safe.getMaxY() - 450.0F);
    addChild(timeTitle);
    auto* time = ui::label(ui::formatTime(result_.elapsedMs), 48.0F, ui::white, true);
    time->setPosition(safe.getMidX(), safe.getMaxY() - 505.0F);
    addChild(time);

    std::string bestText;
    if (result_.isNewBest)
        bestText = result_.previousBestMs > 0 ? "NEW BEST  ·  PREVIOUS "
            + ui::formatTime(result_.previousBestMs) : "FIRST CLEAR  ·  NEW BEST";
    else
        bestText = "BEST  " + ui::formatTime(result_.previousBestMs);
    auto* best = ui::label(bestText, 15.0F, result_.isNewBest ? ui::teal : ui::muted);
    best->setPosition(safe.getMidX(), safe.getMaxY() - 558.0F);
    addChild(best);

    const auto width = std::min(480.0F, safe.size.width - 90.0F);
    const ax::Size buttonSize{width, 68.0F};
    auto* menu = ax::Menu::create();
    menu->setPosition(ax::Vec2::ZERO);
    addChild(menu);
    const auto firstY = safe.getMinY() + 315.0F;

    if (levelOrder_ < 39)
    {
        auto* next = ui::button(
            "NEXT LABYRINTH",
            buttonSize,
            [order = levelOrder_](ax::Object*) { SceneRouter::showGame(order + 1); });
        next->setPosition(safe.getMidX(), firstY);
        menu->addChild(next);
    }
    else
    {
        auto* complete = ui::label(
            "ALL 39 LABYRINTHS ARE OPEN",
            18.0F,
            ui::teal,
            true);
        complete->setPosition(safe.getMidX(), firstY);
        addChild(complete);
    }

    auto* replay = ui::button(
        "REPLAY",
        buttonSize,
        [order = levelOrder_](ax::Object*) { SceneRouter::showGame(order); },
        ui::violet);
    replay->setPosition(safe.getMidX(), firstY - 92.0F);
    menu->addChild(replay);
    auto* chapters = ui::button(
        "CHAPTERS",
        buttonSize,
        [](ax::Object*) { SceneRouter::showCampaign(); },
        ui::tealMuted);
    chapters->setPosition(safe.getMidX(), firstY - 184.0F);
    menu->addChild(chapters);

    auto* mastery = ui::label(
        std::to_string(GameContext::instance().progress().totalStars())
            + " / 117 TOTAL STARS",
        13.0F,
        ui::muted,
        true);
    mastery->setPosition(safe.getMidX(), safe.getMinY() + 62.0F);
    addChild(mastery);
    return true;
}
}  // namespace evermaze
