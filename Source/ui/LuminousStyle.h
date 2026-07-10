#pragma once

#include "axmol.h"

#include <cstdint>
#include <string>
#include <string_view>

namespace evermaze::ui
{
inline constexpr const char* displayFont = "fonts/SpaceGrotesk-Variable.ttf";
inline constexpr const char* bodyFont = "fonts/Inter-Variable.ttf";

inline const ax::Color4F background{0.424F, 0.827F, 0.737F, 1.0F};
inline const ax::Color4F panel{0.0F, 0.0F, 0.0F, 0.82F};
inline const ax::Color4F teal{0.424F, 0.827F, 0.737F, 1.0F};
inline const ax::Color4F tealMuted{0.24F, 0.51F, 0.46F, 1.0F};
inline const ax::Color4F violet{0.502F, 0.263F, 0.502F, 1.0F};
inline const ax::Color4F white{1.0F, 1.0F, 1.0F, 1.0F};
inline const ax::Color4F muted{0.80F, 0.91F, 0.88F, 1.0F};
inline const ax::Color4F danger{0.745F, 0.0F, 0.094F, 1.0F};

ax::Rect safeArea();
void addBackdrop(ax::Node* parent);
ax::Sprite* image(std::string_view path, float width = 0.0F);
ax::Sprite* logo(float width);
ax::Node* starMeter(int filled, float width);
ax::Label* label(
    std::string text,
    float size,
    const ax::Color4F& color = white,
    bool display = false);
ax::MenuItem* button(
    std::string title,
    const ax::Size& size,
    const ax::ccMenuCallback& callback,
    const ax::Color4F& accent = teal);
ax::DrawNode* infinityMark(float width, const ax::Color4F& color = teal);
std::string formatTime(std::int64_t milliseconds);
}  // namespace evermaze::ui
