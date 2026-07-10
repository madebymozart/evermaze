#include "core/CampaignRepository.h"

#include "core/MazeGrid.h"

#include "rapidjson/document.h"
#include "rapidjson/error/en.h"

#include <algorithm>
#include <cctype>
#include <set>
#include <utility>

namespace evermaze
{
namespace
{
using JsonValue = rapidjson::Value;

bool readInt(const JsonValue& object, const char* key, int& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsInt())
        return false;
    output = member->value.GetInt();
    return true;
}

bool readInt64(const JsonValue& object, const char* key, std::int64_t& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsInt64())
        return false;
    output = member->value.GetInt64();
    return true;
}

bool readString(const JsonValue& object, const char* key, std::string& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsString())
        return false;
    output.assign(member->value.GetString(), member->value.GetStringLength());
    return true;
}

bool readPoint(const JsonValue& object, const char* key, GridPoint& output)
{
    const auto member = object.FindMember(key);
    return member != object.MemberEnd() && member->value.IsObject()
           && readInt(member->value, "x", output.x)
           && readInt(member->value, "y", output.y);
}
}

CampaignRepository::CampaignRepository(AssetReader reader)
    : reader_(std::move(reader))
{}

bool CampaignRepository::load(const std::string& manifestPath)
{
    levels_.clear();
    lastError_.clear();
    if (!reader_)
        return fail("campaign asset reader is not configured");
    const auto text = reader_(manifestPath);
    if (!text)
        return fail("unable to read " + manifestPath);

    rapidjson::Document document;
    document.Parse(text->data(), text->size());
    if (document.HasParseError())
    {
        return fail(
            "invalid campaign JSON at byte " + std::to_string(document.GetErrorOffset())
            + ": " + rapidjson::GetParseError_En(document.GetParseError()));
    }
    if (!document.IsObject())
        return fail("campaign manifest must be an object");

    int schemaVersion = 0;
    int chapterCount = 0;
    std::string mode;
    if (!readInt(document, "schemaVersion", schemaVersion) || schemaVersion != 1
        || !readInt(document, "chapterCount", chapterCount) || chapterCount != 13
        || !readString(document, "mode", mode) || mode != "escape")
        return fail("campaign manifest header is unsupported");

    const auto levelsMember = document.FindMember("levels");
    if (levelsMember == document.MemberEnd() || !levelsMember->value.IsArray())
        return fail("campaign manifest does not contain a level array");

    std::set<std::string> identifiers;
    std::set<int> orders;
    for (const auto& value : levelsMember->value.GetArray())
    {
        if (!value.IsObject())
            return fail("campaign level must be an object");
        LevelDefinition definition;
        if (!readString(value, "id", definition.id)
            || !readInt(value, "chapter", definition.chapter)
            || !readInt(value, "order", definition.order)
            || !readString(value, "mapPath", definition.mapPath)
            || !readPoint(value, "playerSpawn", definition.playerSpawn)
            || !readPoint(value, "exit", definition.exit)
            || !readInt64(value, "twoStarMs", definition.twoStarMs)
            || !readInt64(value, "threeStarMs", definition.threeStarMs))
            return fail("campaign level is missing a required field");

        const auto spawns = value.FindMember("llurkerSpawns");
        if (spawns == value.MemberEnd() || !spawns->value.IsArray())
            return fail(definition.id + " has no llurker spawn array");
        for (const auto& spawn : spawns->value.GetArray())
        {
            if (!spawn.IsObject())
                return fail(definition.id + " contains an invalid llurker spawn");
            GridPoint point;
            if (!readInt(spawn, "x", point.x) || !readInt(spawn, "y", point.y))
                return fail(definition.id + " contains an invalid llurker spawn");
            definition.llurkerSpawns.push_back(point);
        }

        if (definition.chapter < 1 || definition.chapter > 13
            || definition.order < 1 || definition.twoStarMs <= definition.threeStarMs
            || definition.threeStarMs <= 0)
            return fail(definition.id + " contains invalid campaign metadata");
        if (!identifiers.insert(definition.id).second || !orders.insert(definition.order).second)
            return fail("campaign contains a duplicate id or order");
        levels_.push_back(std::move(definition));
    }

    std::sort(
        levels_.begin(),
        levels_.end(),
        [](const LevelDefinition& lhs, const LevelDefinition& rhs) {
            return lhs.order < rhs.order;
        });
    if (levels_.size() != 39)
        return fail("Escape campaign must contain exactly 39 levels");
    for (std::size_t index = 0; index < levels_.size(); ++index)
    {
        const auto expectedOrder = static_cast<int>(index + 1);
        const auto expectedId =
            std::string("escape-") + (expectedOrder < 10 ? "0" : "")
            + std::to_string(expectedOrder);
        if (levels_[index].order != expectedOrder || levels_[index].id != expectedId
            || levels_[index].chapter != (expectedOrder - 1) / 3 + 1)
            return fail("Escape campaign sequence is not stable");
    }
    return true;
}

const std::vector<LevelDefinition>& CampaignRepository::levels() const
{
    return levels_;
}

const LevelDefinition* CampaignRepository::level(const std::string& id) const
{
    const auto found = std::find_if(
        levels_.begin(),
        levels_.end(),
        [&id](const LevelDefinition& value) { return value.id == id; });
    return found == levels_.end() ? nullptr : &*found;
}

const LevelDefinition* CampaignRepository::levelAtOrder(int order) const
{
    const auto found = std::find_if(
        levels_.begin(),
        levels_.end(),
        [order](const LevelDefinition& value) { return value.order == order; });
    return found == levels_.end() ? nullptr : &*found;
}

std::shared_ptr<const MazeGrid> CampaignRepository::loadMaze(const LevelDefinition& level)
{
    lastError_.clear();
    const auto text = reader_(level.mapPath);
    if (!text)
    {
        fail("unable to read " + level.mapPath);
        return {};
    }

    rapidjson::Document document;
    document.Parse(text->data(), text->size());
    if (document.HasParseError() || !document.IsObject())
    {
        fail("invalid navigation JSON for " + level.id);
        return {};
    }
    int schemaVersion = 0;
    int width = 0;
    int height = 0;
    std::string identifier;
    if (!readInt(document, "schemaVersion", schemaVersion) || schemaVersion != 1
        || !readString(document, "id", identifier) || identifier != level.id
        || !readInt(document, "width", width) || !readInt(document, "height", height)
        || width <= 0 || height <= 0)
    {
        fail("invalid navigation header for " + level.id);
        return {};
    }

    const auto rows = document.FindMember("rows");
    if (rows == document.MemberEnd() || !rows->value.IsArray()
        || rows->value.Size() != static_cast<rapidjson::SizeType>(height))
    {
        fail("invalid navigation rows for " + level.id);
        return {};
    }

    std::vector<std::uint8_t> cells;
    cells.reserve(static_cast<std::size_t>(width * height));
    for (const auto& row : rows->value.GetArray())
    {
        if (!row.IsString() || row.GetStringLength() != static_cast<rapidjson::SizeType>(width))
        {
            fail("invalid navigation row width for " + level.id);
            return {};
        }
        for (rapidjson::SizeType index = 0; index < row.GetStringLength(); ++index)
        {
            const auto character = static_cast<unsigned char>(row.GetString()[index]);
            if (!std::isxdigit(character))
            {
                fail("navigation row contains a non-hex mask for " + level.id);
                return {};
            }
            const auto value = character <= '9' ? character - '0'
                                                : std::tolower(character) - 'a' + 10;
            cells.push_back(static_cast<std::uint8_t>(value));
        }
    }

    auto maze = std::make_shared<MazeGrid>(width, height, std::move(cells));
    std::string error;
    if (!maze->isValid(&error) || !maze->isTraversable(level.playerSpawn)
        || !maze->isTraversable(level.exit)
        || maze->shortestPath(level.playerSpawn, level.exit).empty())
    {
        fail("invalid navigation for " + level.id + ": " + error);
        return {};
    }
    return maze;
}

const std::string& CampaignRepository::lastError() const
{
    return lastError_;
}

bool CampaignRepository::fail(std::string message)
{
    lastError_ = std::move(message);
    return false;
}
}  // namespace evermaze
