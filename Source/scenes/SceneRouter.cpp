#include "scenes/SceneRouter.h"

#include "scenes/CampaignScene.h"
#include "scenes/GameScene.h"
#include "scenes/HomeScene.h"
#include "scenes/ResultsScene.h"

#include "axmol.h"

namespace evermaze
{
namespace
{
void replace(ax::Scene* scene)
{
    auto* transition = ax::TransitionFade::create(
        0.32F,
        scene,
        ax::Color3B(3, 9, 18));
    ax::Director::getInstance()->replaceScene(transition);
}
}

void SceneRouter::showHome()
{
    replace(HomeScene::create());
}

void SceneRouter::showCampaign()
{
    replace(CampaignScene::create());
}

void SceneRouter::showGame(int levelOrder)
{
    replace(GameScene::create(levelOrder));
}

void SceneRouter::showResults(LevelResult result, int levelOrder)
{
    replace(ResultsScene::create(std::move(result), levelOrder));
}
}  // namespace evermaze
