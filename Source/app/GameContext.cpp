#include "app/GameContext.h"

#include "audio/AudioEngine.h"
#include "platform/FileUtils.h"

#include <filesystem>
#include <optional>

namespace evermaze
{
GameContext& GameContext::instance()
{
    static GameContext context;
    return context;
}

bool GameContext::initialize()
{
    if (campaign_ && progress_)
        return true;

    auto* files = ax::FileUtils::getInstance();
    campaign_ = std::make_unique<CampaignRepository>(
        [files](const std::string& path) -> std::optional<std::string> {
            if (!files->isFileExist(path))
                return std::nullopt;
            return files->getStringFromFile(path);
        });
    if (!campaign_->load())
    {
        lastError_ = campaign_->lastError();
        return false;
    }

    const auto savePath =
        std::filesystem::path(files->getWritablePath()) / "evermaze-save-v1.json";
    progress_ = std::make_unique<ProgressStore>(savePath);
    if (!progress_->load())
    {
        lastError_ = progress_->lastError();
        if (!progress_->save())
        {
            lastError_ += "; " + progress_->lastError();
            return false;
        }
    }

    ax::AudioEngine::preload("audio/moon-ray.ogg");
    ax::AudioEngine::preload("audio/turn.ogg");
    ax::AudioEngine::preload("audio/complete.ogg");
    ax::AudioEngine::preload("audio/fail.ogg");
    return true;
}

void GameContext::startMusic()
{
    if (!progress_)
        return;
    if (musicId_ == ax::AudioEngine::INVALID_AUDIO_ID)
    {
        musicId_ = ax::AudioEngine::play2d(
            "audio/moon-ray.ogg",
            true,
            progress_->data().settings.musicVolume);
    }
    applyAudioSettings();
}

void GameContext::playEffect(const std::string& path)
{
    if (!progress_)
        return;
    ax::AudioEngine::play2d(
        path,
        false,
        progress_->data().settings.effectsVolume);
}

void GameContext::applyAudioSettings()
{
    if (progress_ && musicId_ != ax::AudioEngine::INVALID_AUDIO_ID)
        ax::AudioEngine::setVolume(musicId_, progress_->data().settings.musicVolume);
}

LevelResult GameContext::recordCompletion(LevelResult result, int levelOrder)
{
    return progress_->recordCompletion(std::move(result), levelOrder);
}

CampaignRepository& GameContext::campaign()
{
    return *campaign_;
}

ProgressStore& GameContext::progress()
{
    return *progress_;
}

const std::string& GameContext::lastError() const
{
    return lastError_;
}
}  // namespace evermaze
