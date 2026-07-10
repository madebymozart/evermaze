#include "ui/SettingsOverlay.h"

#include "app/GameContext.h"
#include "platform/Device.h"
#include "ui/LuminousStyle.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace evermaze
{
namespace
{
std::string toggleText(const char* title, bool enabled)
{
    return std::string(title) + (enabled ? "  ·  ON" : "  ·  OFF");
}

std::string volumeText(const char* title, float value)
{
    return std::string(title) + "  ·  "
           + std::to_string(static_cast<int>(std::lround(value * 100.0F))) + "%";
}

float nextVolume(float current)
{
    const auto quantized = std::round(current * 4.0F) / 4.0F;
    return quantized <= 0.0F ? 1.0F : std::max(0.0F, quantized - 0.25F);
}
}

SettingsOverlay* SettingsOverlay::create(std::function<void()> onClose)
{
    auto* overlay = new SettingsOverlay();
    if (overlay && overlay->initWithCallback(std::move(onClose)))
    {
        overlay->autorelease();
        return overlay;
    }
    delete overlay;
    return nullptr;
}

bool SettingsOverlay::initWithCallback(std::function<void()> onClose)
{
    if (!Layer::init())
        return false;
    onClose_ = std::move(onClose);

    const auto visible = ax::Director::getInstance()->getVisibleSize();
    const auto origin = ax::Director::getInstance()->getVisibleOrigin();
    auto* shield = ax::LayerColor::create(ax::Color4B(2, 6, 13, 238));
    shield->setContentSize(visible);
    shield->setPosition(origin);
    addChild(shield, -1);

    auto* listener = ax::EventListenerTouchOneByOne::create();
    listener->setSwallowTouches(true);
    listener->onTouchBegan = [](ax::Touch*, ax::Event*) { return true; };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
    rebuild();
    return true;
}

void SettingsOverlay::rebuild()
{
    if (content_)
        content_->removeFromParent();
    content_ = ax::Node::create();
    addChild(content_);

    const auto safe = ui::safeArea();
    auto* frame = ax::DrawNode::create();
    frame->drawSolidRect(
        safe.origin + ax::Vec2(22.0F, 22.0F),
        safe.origin + safe.size - ax::Vec2(22.0F, 22.0F),
        ax::Color4F(ui::panel.r, ui::panel.g, ui::panel.b, 0.985F));
    frame->drawRect(
        safe.origin + ax::Vec2(22.0F, 22.0F),
        safe.origin + safe.size - ax::Vec2(22.0F, 22.0F),
        ax::Color4F(ui::teal.r, ui::teal.g, ui::teal.b, 0.35F),
        1.5F);
    content_->addChild(frame);

    auto* title = ui::label("SETTINGS", 34.0F, ui::white, true);
    title->setPosition(safe.getMidX(), safe.getMaxY() - 78.0F);
    content_->addChild(title);

    auto settings = GameContext::instance().progress().data().settings;
    const auto width = std::min(560.0F, safe.size.width - 76.0F);
    const ax::Size buttonSize{width, 58.0F};
    auto* menu = ax::Menu::create();
    menu->setPosition(ax::Vec2::ZERO);
    content_->addChild(menu);

    std::vector<ax::MenuItem*> items;
    items.push_back(ui::button(
        toggleText("REVERSE SWIPE", settings.reverseSwipe),
        buttonSize,
        [this](ax::Object*) {
            auto value = GameContext::instance().progress().data().settings;
            value.reverseSwipe = !value.reverseSwipe;
            GameContext::instance().progress().updateSettings(value);
            rebuild();
        }));
    items.push_back(ui::button(
        volumeText("MUSIC", settings.musicVolume),
        buttonSize,
        [this](ax::Object*) {
            auto value = GameContext::instance().progress().data().settings;
            value.musicVolume = nextVolume(value.musicVolume);
            GameContext::instance().progress().updateSettings(value);
            GameContext::instance().applyAudioSettings();
            rebuild();
        }));
    items.push_back(ui::button(
        volumeText("EFFECTS", settings.effectsVolume),
        buttonSize,
        [this](ax::Object*) {
            auto value = GameContext::instance().progress().data().settings;
            value.effectsVolume = nextVolume(value.effectsVolume);
            GameContext::instance().progress().updateSettings(value);
            rebuild();
        }));
    items.push_back(ui::button(
        toggleText("HAPTICS", settings.haptics),
        buttonSize,
        [this](ax::Object*) {
            auto value = GameContext::instance().progress().data().settings;
            value.haptics = !value.haptics;
            GameContext::instance().progress().updateSettings(value);
            if (value.haptics)
                ax::Device::impactOccurred(
                    ax::Device::ImpactFeedbackStyleLight);
            rebuild();
        }));
    items.push_back(ui::button(
        toggleText("REDUCED MOTION", settings.reducedMotion),
        buttonSize,
        [this](ax::Object*) {
            auto value = GameContext::instance().progress().data().settings;
            value.reducedMotion = !value.reducedMotion;
            GameContext::instance().progress().updateSettings(value);
            rebuild();
        }));
    items.push_back(ui::button(
        confirmReset_ ? "TAP AGAIN TO RESET PROGRESS" : "RESET PROGRESS",
        buttonSize,
        [this](ax::Object*) {
            if (!confirmReset_)
            {
                confirmReset_ = true;
                rebuild();
                return;
            }
            GameContext::instance().progress().reset();
            confirmReset_ = false;
            rebuild();
        },
        confirmReset_ ? ui::danger : ui::violet));
    items.push_back(ui::button(
        "DONE",
        buttonSize,
        [this](ax::Object*) { close(); },
        ui::teal));

    const auto available = safe.size.height - 210.0F;
    const auto spacing = std::min(72.0F, available / static_cast<float>(items.size()));
    const auto firstY = safe.getMaxY() - 150.0F;
    for (std::size_t index = 0; index < items.size(); ++index)
    {
        items[index]->setPosition(
            safe.getMidX(),
            firstY - spacing * static_cast<float>(index));
        menu->addChild(items[index]);
    }
}

void SettingsOverlay::persist()
{
    GameContext::instance().progress().save();
}

void SettingsOverlay::close()
{
    persist();
    if (onClose_)
        onClose_();
    removeFromParent();
}
}  // namespace evermaze
