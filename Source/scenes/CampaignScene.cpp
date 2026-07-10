#include "scenes/CampaignScene.h"

#include "app/GameContext.h"
#include "scenes/SceneRouter.h"
#include "ui/LuminousStyle.h"

#include "ui/UIScrollView.h"

#include <algorithm>
#include <string>

namespace evermaze
{
CampaignScene* CampaignScene::create()
{
    return ax::utils::createInstance<CampaignScene>();
}

bool CampaignScene::init()
{
    if (!Scene::init())
        return false;
    ui::addBackdrop(this);
    const auto safe = ui::safeArea();
    const auto& progress = GameContext::instance().progress();

    auto* modeIcon = ui::image("original/ui/asset_levels_escape.png", 92.0F);
    modeIcon->setPosition(safe.getMidX(), safe.getMaxY() - 75.0F);
    addChild(modeIcon);

    auto* title = ui::label("ESCAPE", 32.0F, ui::white, true);
    title->setPosition(safe.getMidX(), safe.getMaxY() - 145.0F);
    addChild(title);

    auto* score = ui::label(
        "STARS  " + std::to_string(progress.totalStars()),
        15.0F,
        ui::white,
        true);
    score->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE_RIGHT);
    score->setPosition(safe.getMaxX() - 34.0F, safe.getMaxY() - 72.0F);
    addChild(score);

    auto* backMenu = ax::Menu::create();
    backMenu->setPosition(ax::Vec2::ZERO);
    auto* back = ax::MenuItem::create(
        [](ax::Object*) { SceneRouter::showHome(); });
    back->setContentSize({68.0F, 76.0F});
    auto* backIcon = ui::image("original/ui/asset_levels_back.png", 32.0F);
    backIcon->setPosition(34.0F, 38.0F);
    back->addChild(backIcon);
    back->setPosition(safe.getMinX() + 56.0F, safe.getMaxY() - 74.0F);
    backMenu->addChild(back);
    addChild(backMenu, 20);

    const auto scrollSize =
        ax::Size(safe.size.width - 40.0F, safe.size.height - 230.0F);
    auto* scroll = ax::ui::ScrollView::create();
    scroll->setDirection(ax::ui::ScrollView::Direction::VERTICAL);
    scroll->setBounceEnabled(true);
    scroll->setScrollBarEnabled(false);
    scroll->setContentSize(scrollSize);
    scroll->setPosition(safe.origin + ax::Vec2(20.0F, 28.0F));
    const auto rowHeight = 132.0F;
    const auto innerHeight = 13.0F * rowHeight + 24.0F;
    scroll->setInnerContainerSize({scrollSize.width, innerHeight});
    addChild(scroll);

    auto* menu = ax::Menu::create();
    menu->setPosition(ax::Vec2::ZERO);
    scroll->addChild(menu);

    const auto labelWidth = std::min(112.0F, scrollSize.width * 0.22F);
    const auto gap = 6.0F;
    const auto buttonWidth = std::min(
        108.0F,
        (scrollSize.width - labelWidth - gap * 5.0F) / 3.0F);
    for (int chapter = 1; chapter <= 13; ++chapter)
    {
        const auto y = innerHeight - 70.0F - (chapter - 1) * rowHeight;
        auto* chapterLabel = ui::label(
            "CHAPTER\n" + (chapter < 10 ? std::string("0") : std::string())
                + std::to_string(chapter),
            14.0F,
            ui::white,
            true);
        chapterLabel->setAlignment(
            ax::TextHAlignment::LEFT,
            ax::TextVAlignment::CENTER);
        chapterLabel->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE_LEFT);
        chapterLabel->setPosition(gap, y);
        scroll->addChild(chapterLabel);

        for (int offset = 0; offset < 3; ++offset)
        {
            const auto order = (chapter - 1) * 3 + offset + 1;
            const auto* definition =
                GameContext::instance().campaign().levelAtOrder(order);
            if (!definition)
                continue;
            const auto record =
                progress.data().levels.find(definition->id);
            const auto stars =
                record == progress.data().levels.end() ? 0 : record->second.stars;
            const auto unlocked = progress.isUnlocked(order);
            auto* item = ax::MenuItem::create(
                [order](ax::Object*) { SceneRouter::showGame(order); });
            item->setContentSize({buttonWidth, buttonWidth + 24.0F});

            auto* ring = ui::image("original/ui/asset_levels_level.png", buttonWidth);
            ring->setPosition(buttonWidth * 0.5F, buttonWidth * 0.5F + 12.0F);
            item->addChild(ring);

            auto* number = ui::label(
                order < 10 ? "0" + std::to_string(order) : std::to_string(order),
                27.0F,
                ui::white,
                true);
            number->setPosition(buttonWidth * 0.5F, buttonWidth * 0.5F + 12.0F);
            item->addChild(number);

            if (unlocked)
            {
                auto* mastery = ui::starMeter(stars, buttonWidth * 0.54F);
                mastery->setPosition(buttonWidth * 0.5F, 3.0F);
                item->addChild(mastery);
            }
            else
            {
                auto* locked = ui::label("LOCKED", 10.0F, ui::white, true);
                locked->setPosition(buttonWidth * 0.5F, 3.0F);
                item->addChild(locked);
            }

            item->setPosition(
                labelWidth + gap * 2.0F + buttonWidth * (offset + 0.5F)
                    + gap * offset,
                y);
            item->setEnabled(unlocked);
            if (!unlocked)
                item->setOpacity(70);
            item->setCallbackSelected(
                [item](ax::Object*) { item->setOpacity(150); },
                [item, unlocked](ax::Object*) { item->setOpacity(unlocked ? 255 : 70); });
            menu->addChild(item);
        }
    }
    return true;
}
}  // namespace evermaze
