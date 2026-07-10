#pragma once

#include "core/GameTypes.h"

#include <filesystem>
#include <string>

namespace evermaze
{
class ProgressStore
{
public:
    explicit ProgressStore(std::filesystem::path savePath);

    bool load();
    bool save();
    LevelResult recordCompletion(LevelResult result, int levelOrder, int campaignSize = 39);
    bool updateSettings(const Settings& settings);
    bool setTutorialComplete(bool complete);
    bool reset();

    [[nodiscard]] const ProgressData& data() const;
    [[nodiscard]] bool isUnlocked(int levelOrder) const;
    [[nodiscard]] int totalStars() const;
    [[nodiscard]] const std::string& lastError() const;

private:
    bool fail(std::string message);
    void quarantineInvalidSave();

    std::filesystem::path savePath_;
    ProgressData data_;
    std::string lastError_;
};
}  // namespace evermaze
