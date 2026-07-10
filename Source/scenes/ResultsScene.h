#pragma once

#include "axmol.h"
#include "core/GameTypes.h"

namespace evermaze
{
class ResultsScene final : public ax::Scene
{
public:
    static ResultsScene* create(LevelResult result, int levelOrder);

private:
    bool initWithResult(LevelResult result, int levelOrder);

    LevelResult result_;
    int levelOrder_{1};
};
}  // namespace evermaze
