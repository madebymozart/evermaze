#pragma once

#include "core/GameTypes.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace evermaze
{
class MazeGrid;

class CampaignRepository
{
public:
    using AssetReader = std::function<std::optional<std::string>(const std::string&)>;

    explicit CampaignRepository(AssetReader reader);

    bool load(const std::string& manifestPath = "campaign/escape.json");
    [[nodiscard]] const std::vector<LevelDefinition>& levels() const;
    [[nodiscard]] const LevelDefinition* level(const std::string& id) const;
    [[nodiscard]] const LevelDefinition* levelAtOrder(int order) const;
    [[nodiscard]] std::shared_ptr<const MazeGrid> loadMaze(const LevelDefinition& level);
    [[nodiscard]] const std::string& lastError() const;

private:
    bool fail(std::string message);

    AssetReader reader_;
    std::vector<LevelDefinition> levels_;
    std::string lastError_;
};
}  // namespace evermaze
