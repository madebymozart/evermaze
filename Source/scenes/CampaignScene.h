#pragma once

#include "axmol.h"

namespace evermaze
{
class CampaignScene final : public ax::Scene
{
public:
    static CampaignScene* create();
    bool init() override;
};
}  // namespace evermaze
