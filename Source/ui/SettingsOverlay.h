#pragma once

#include "axmol.h"

#include <functional>

namespace evermaze
{
class SettingsOverlay final : public ax::Layer
{
public:
    static SettingsOverlay* create(std::function<void()> onClose = {});

private:
    bool initWithCallback(std::function<void()> onClose);
    void rebuild();
    void persist();
    void close();

    std::function<void()> onClose_;
    ax::Node* content_{nullptr};
    bool confirmReset_{false};
};
}  // namespace evermaze
