#include "ui/LuminousStyle.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace evermaze::ui
{
ax::Rect safeArea()
{
    return ax::Director::getInstance()->getSafeAreaRect();
}

void addBackdrop(ax::Node* parent)
{
    const auto visible = ax::Director::getInstance()->getVisibleSize();
    const auto origin = ax::Director::getInstance()->getVisibleOrigin();

    auto* color = ax::LayerColor::create(ax::Color4B(108, 211, 188, 255));
    color->setContentSize(visible);
    color->setPosition(origin);
    parent->addChild(color, -30);

    auto* gradient = ax::LayerGradient::create(
        ax::Color4B(0, 0, 0, 255),
        ax::Color4B(0, 0, 0, 0),
        ax::Vec2(0.0F, -1.0F));
    gradient->setContentSize(visible);
    gradient->setPosition(origin);
    parent->addChild(gradient, -29);

    auto* patternTrack = ax::Node::create();
    const auto configurePattern = [&](bool flipped) {
        auto* pattern = ax::Sprite::create("original/backgrounds/evermaze.png");
        if (!pattern)
            return static_cast<ax::Sprite*>(nullptr);
        const auto source = pattern->getContentSize();
        const auto scale = std::max(
            visible.width / source.width,
            visible.height / source.height);
        pattern->setScale(scale);
        pattern->setFlippedX(flipped);
        return pattern;
    };

    auto* first = configurePattern(false);
    auto* second = configurePattern(true);
    if (first && second)
    {
        const auto scaledWidth = first->getContentSize().width * first->getScaleX();
        const auto center = origin + ax::Vec2(visible.width * 0.5F, visible.height * 0.5F);
        first->setPosition(center);
        second->setPosition(center + ax::Vec2(scaledWidth, 0.0F));
        patternTrack->addChild(first);
        patternTrack->addChild(second);
        patternTrack->runAction(ax::RepeatForever::create(ax::Sequence::create(
            ax::MoveBy::create(scaledWidth / 120.0F, {-scaledWidth, 0.0F}),
            ax::Place::create(ax::Vec2::ZERO),
            nullptr)));
        parent->addChild(patternTrack, -28);
    }
}

ax::Sprite* image(std::string_view path, float width)
{
    auto* result = ax::Sprite::create(path);
    if (result && width > 0.0F && result->getContentSize().width > 0.0F)
        result->setScale(width / result->getContentSize().width);
    return result;
}

ax::Sprite* logo(float width)
{
    return image("original/ui/asset_modes_logo.png", width);
}

ax::Node* starMeter(int filled, float width)
{
    constexpr float starWidth = 49.0F;
    constexpr float starHeight = 43.0F;
    constexpr float sourceWidth = starWidth * 3.0F;

    auto* row = ax::Node::create();
    row->setContentSize({sourceWidth, starHeight});
    row->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE);
    filled = std::clamp(filled, 0, 3);
    for (int index = 0; index < 3; ++index)
    {
        const auto* path = index < filled
            ? "original/ui/asset_levels_stars_filled.png"
            : "original/ui/asset_levels_stars.png";
        auto* star = ax::Sprite::create(
            path,
            ax::Rect(index * starWidth, 0.0F, starWidth, starHeight));
        if (!star)
            continue;
        star->setPosition(index * starWidth + starWidth * 0.5F, starHeight * 0.5F);
        row->addChild(star);
    }
    if (width > 0.0F)
        row->setScale(width / sourceWidth);
    return row;
}

ax::Label* label(std::string text, float size, const ax::Color4F& color, bool display)
{
    auto* result = ax::Label::createWithTTF(
        text,
        display ? displayFont : bodyFont,
        size);
    result->setTextColor(ax::Color4B(color));
    return result;
}

ax::MenuItem* button(
    std::string title,
    const ax::Size& size,
    const ax::ccMenuCallback& callback,
    const ax::Color4F& accent)
{
    auto* item = ax::MenuItem::create(callback);
    item->setContentSize(size);
    item->setAnchorPoint(ax::Vec2::ANCHOR_MIDDLE);
    item->setCascadeOpacityEnabled(true);

    auto* plate = ax::DrawNode::create();
    plate->drawSolidRect(
        ax::Vec2::ZERO,
        ax::Vec2(size.width, size.height),
        ax::Color4F(0.0F, 0.0F, 0.0F, 0.16F));
    plate->drawRect(
        ax::Vec2(1.0F, 1.0F),
        ax::Vec2(size.width - 1.0F, size.height - 1.0F),
        ax::Color4F(white.r, white.g, white.b, 0.88F),
        2.0F);
    item->addChild(plate);

    auto* text = label(std::move(title), 20.0F, white, true);
    text->setPosition(size.width * 0.5F, size.height * 0.5F);
    text->setOverflow(ax::Label::Overflow::SHRINK);
    text->setDimensions(size.width - 20.0F, size.height - 10.0F);
    text->setHorizontalAlignment(ax::TextHAlignment::CENTER);
    text->setVerticalAlignment(ax::TextVAlignment::CENTER);
    item->addChild(text);

    item->setCallbackSelected(
        [item](ax::Object*) { item->setOpacity(185); },
        [item](ax::Object*) { item->setOpacity(255); });
    return item;
}

ax::DrawNode* infinityMark(float width, const ax::Color4F& color)
{
    auto* draw = ax::DrawNode::create();
    const auto height = width * 0.34F;
    const auto center = ax::Vec2(width * 0.5F, height * 0.5F);
    const auto left = ax::Vec2(0.0F, center.y);
    const auto right = ax::Vec2(width, center.y);
    const auto middle = center;
    const auto thickness = std::max(2.0F, width * 0.018F);
    const auto glow = ax::Color4F(color.r, color.g, color.b, 0.16F);

    for (const auto lineWidth : {thickness * 3.5F, thickness})
    {
        const auto lineColor = lineWidth == thickness ? color : glow;
        draw->drawCubicBezier(
            middle,
            ax::Vec2(width * 0.32F, height * 1.12F),
            ax::Vec2(width * 0.02F, height * 1.02F),
            left,
            28,
            lineColor,
            lineWidth);
        draw->drawCubicBezier(
            left,
            ax::Vec2(width * 0.02F, -height * 0.02F),
            ax::Vec2(width * 0.32F, -height * 0.12F),
            middle,
            28,
            lineColor,
            lineWidth);
        draw->drawCubicBezier(
            middle,
            ax::Vec2(width * 0.68F, height * 1.12F),
            ax::Vec2(width * 0.98F, height * 1.02F),
            right,
            28,
            lineColor,
            lineWidth);
        draw->drawCubicBezier(
            right,
            ax::Vec2(width * 0.98F, -height * 0.02F),
            ax::Vec2(width * 0.68F, -height * 0.12F),
            middle,
            28,
            lineColor,
            lineWidth);
    }
    draw->setContentSize({width, height});
    return draw;
}

std::string formatTime(std::int64_t milliseconds)
{
    milliseconds = std::max<std::int64_t>(0, milliseconds);
    const auto minutes = milliseconds / 60'000;
    const auto seconds = (milliseconds / 1'000) % 60;
    const auto hundredths = (milliseconds % 1'000) / 10;
    std::ostringstream stream;
    stream << std::setfill('0');
    if (minutes > 0)
        stream << minutes << ':' << std::setw(2);
    stream << seconds << '.' << std::setw(2) << hundredths;
    return stream.str();
}
}  // namespace evermaze::ui
