#include "scenes/HomeScene.h"

#include "app/GameContext.h"
#include "scenes/SceneRouter.h"
#include "ui/LuminousStyle.h"
#include "ui/SettingsOverlay.h"

#include <algorithm>

namespace evermaze
{
HomeScene* HomeScene::create()
{
    return ax::utils::createInstance<HomeScene>();
}

bool HomeScene::init()
{
    if (!Scene::init())
        return false;
    ui::addBackdrop(this);
    GameContext::instance().startMusic();

    const auto safe = ui::safeArea();
    auto* mark = ui::logo(std::min(230.0F, safe.size.width * 0.38F));
    mark->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE);
    mark->setPosition(safe.getMidX(), safe.getMaxY() - 145.0F);
    addChild(mark);

    auto* title = ui::label("EVERMAZE", 38.0F, ui::white, true);
    title->setAdditionalKerning(5.0F);
    title->setPosition(safe.getMidX(), safe.getMaxY() - 225.0F);
    addChild(title);

    auto* escape = ui::image(
        "original/ui/asset_modes_escape.png",
        std::min(230.0F, safe.size.width * 0.40F));
    escape->setPosition(safe.getMidX(), safe.getMidY() + 105.0F);
    addChild(escape);

    auto* mode = ui::label("ESCAPE", 32.0F, ui::white, true);
    mode->setPosition(safe.getMidX(), safe.getMidY() - 70.0F);
    addChild(mode);

    auto* subtitle = ui::label("Find the exit & avoid Llurkers!", 19.0F, ui::white, true);
    subtitle->setPosition(safe.getMidX(), safe.getMidY() - 112.0F);
    addChild(subtitle);

    const auto width = std::min(500.0F, safe.size.width - 88.0F);
    const ax::Size buttonSize{width, 70.0F};
    auto* menu = ax::Menu::create();
    menu->setPosition(ax::Vec2::ZERO);
    addChild(menu);

    const auto highest =
        GameContext::instance().progress().data().highestUnlockedLevel;
    auto* continueItem = ui::button(
        highest == 1 ? "ENTER THE MAZE" : "CONTINUE  ·  LEVEL " + std::to_string(highest),
        buttonSize,
        [highest](ax::Object*) { SceneRouter::showGame(highest); });
    auto* campaignItem = ui::button(
        "CHAPTERS",
        buttonSize,
        [](ax::Object*) { SceneRouter::showCampaign(); });

    const auto firstY = safe.getMinY() + 245.0F;
    continueItem->setPosition(safe.getMidX(), firstY);
    campaignItem->setPosition(safe.getMidX(), firstY - 94.0F);
    menu->addChild(continueItem);
    menu->addChild(campaignItem);

    auto* settingsShortcut = ax::MenuItem::create(
        [this](ax::Object*) { addChild(SettingsOverlay::create(), 1000); });
    settingsShortcut->setContentSize({72.0F, 72.0F});
    auto* settingsIcon = ui::image("original/ui/asset_modes_settings.png", 48.0F);
    settingsIcon->setPosition(36.0F, 36.0F);
    settingsShortcut->addChild(settingsIcon);
    settingsShortcut->setPosition(safe.getMinX() + 70.0F, safe.getMaxY() - 78.0F);
    menu->addChild(settingsShortcut);

    auto* footer = ui::label(
        "39 MAZES  ·  OFFLINE  ·  NO ADS",
        12.0F,
        ui::muted);
    footer->setPosition(safe.getMidX(), safe.getMinY() + 60.0F);
    footer->setDimensions(safe.size.width - 60.0F, 40.0F);
    footer->setAlignment(ax::TextHAlignment::CENTER);
    addChild(footer);
    return true;
}
}  // namespace evermaze
