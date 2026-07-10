#pragma once

#include "core/CampaignRepository.h"
#include "core/ProgressStore.h"

#include <memory>
#include <string>

namespace evermaze
{
class GameContext
{
public:
    static GameContext& instance();

    bool initialize();
    void startMusic();
    void playEffect(const std::string& path);
    void applyAudioSettings();
    LevelResult recordCompletion(LevelResult result, int levelOrder);

    [[nodiscard]] CampaignRepository& campaign();
    [[nodiscard]] ProgressStore& progress();
    [[nodiscard]] const std::string& lastError() const;

private:
    GameContext() = default;

    std::unique_ptr<CampaignRepository> campaign_;
    std::unique_ptr<ProgressStore> progress_;
    int musicId_{-1};
    std::string lastError_;
};
}  // namespace evermaze
