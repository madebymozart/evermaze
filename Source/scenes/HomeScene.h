#pragma once

#include "axmol.h"

namespace evermaze
{
class HomeScene final : public ax::Scene
{
public:
    static HomeScene* create();
    bool init() override;
};
}  // namespace evermaze
