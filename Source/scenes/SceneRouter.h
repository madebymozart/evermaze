#pragma once

#include "core/GameTypes.h"

namespace evermaze
{
class SceneRouter
{
public:
    static void showHome();
    static void showCampaign();
    static void showGame(int levelOrder);
    static void showResults(LevelResult result, int levelOrder);
};
}  // namespace evermaze
