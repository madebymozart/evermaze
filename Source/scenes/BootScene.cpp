#include "scenes/BootScene.h"

#include "app/GameContext.h"
#include "scenes/SceneRouter.h"
#include "ui/LuminousStyle.h"

namespace evermaze
{
bool BootScene::init()
{
    if (!Scene::init())
        return false;
    ui::addBackdrop(this);
    const auto safe = ui::safeArea();

    auto* mark = ui::logo(220.0F);
    mark->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE);
    mark->setPosition(safe.getMidX(), safe.getMidY() + 46.0F);
    addChild(mark);

    auto* title = ui::label("EVERMAZE", 42.0F, ui::white, true);
    title->setPosition(safe.getMidX(), safe.getMidY() - 65.0F);
    title->setAdditionalKerning(6.0F);
    addChild(title);

    if (!GameContext::instance().initialize())
    {
        auto* error = ui::label(
            "EVERMAZE COULD NOT LOAD\n" + GameContext::instance().lastError(),
            18.0F,
            ui::danger);
        error->setAlignment(
            ax::TextHAlignment::CENTER,
            ax::TextVAlignment::CENTER);
        error->setDimensions(safe.size.width - 80.0F, 180.0F);
        error->setPosition(safe.getMidX(), safe.getMinY() + 150.0F);
        addChild(error);
        return true;
    }

    scheduleOnce(
        [](float) { SceneRouter::showHome(); },
        0.28F,
        "boot-home");
    return true;
}
}  // namespace evermaze
