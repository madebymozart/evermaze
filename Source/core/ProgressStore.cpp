#include "core/ProgressStore.h"

#include "rapidjson/document.h"
#include "rapidjson/prettywriter.h"
#include "rapidjson/stringbuffer.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <numeric>
#include <system_error>
#include <utility>

namespace evermaze
{
namespace
{
using JsonValue = rapidjson::Value;

bool readBool(const JsonValue& object, const char* key, bool& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsBool())
        return false;
    output = member->value.GetBool();
    return true;
}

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

bool readFloat(const JsonValue& object, const char* key, float& output)
{
    const auto member = object.FindMember(key);
    if (member == object.MemberEnd() || !member->value.IsNumber())
        return false;
    output = member->value.GetFloat();
    return true;
}
}

ProgressStore::ProgressStore(std::filesystem::path savePath)
    : savePath_(std::move(savePath))
{}

bool ProgressStore::load()
{
    data_ = {};
    lastError_.clear();
    if (!std::filesystem::exists(savePath_))
        return true;

    std::ifstream input(savePath_, std::ios::binary);
    if (!input)
        return fail("unable to open local save");
    const std::string text{
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()};

    rapidjson::Document document;
    document.Parse(text.data(), text.size());
    if (document.HasParseError() || !document.IsObject())
    {
        quarantineInvalidSave();
        return fail("invalid local save was quarantined");
    }

    ProgressData loaded;
    if (!readInt(document, "schemaVersion", loaded.schemaVersion)
        || loaded.schemaVersion != 1
        || !readBool(document, "tutorialComplete", loaded.tutorialComplete)
        || !readInt(document, "highestUnlockedLevel", loaded.highestUnlockedLevel)
        || loaded.highestUnlockedLevel < 1)
    {
        quarantineInvalidSave();
        return fail("unsupported local save was quarantined");
    }

    const auto settings = document.FindMember("settings");
    if (settings == document.MemberEnd() || !settings->value.IsObject()
        || !readBool(settings->value, "reverseSwipe", loaded.settings.reverseSwipe)
        || !readFloat(settings->value, "musicVolume", loaded.settings.musicVolume)
        || !readFloat(settings->value, "effectsVolume", loaded.settings.effectsVolume)
        || !readBool(settings->value, "haptics", loaded.settings.haptics)
        || !readBool(settings->value, "reducedMotion", loaded.settings.reducedMotion))
    {
        quarantineInvalidSave();
        return fail("local settings were invalid and the save was quarantined");
    }
    loaded.settings.musicVolume = std::clamp(loaded.settings.musicVolume, 0.0F, 1.0F);
    loaded.settings.effectsVolume = std::clamp(loaded.settings.effectsVolume, 0.0F, 1.0F);

    const auto levels = document.FindMember("levels");
    if (levels == document.MemberEnd() || !levels->value.IsObject())
    {
        quarantineInvalidSave();
        return fail("local level progress was invalid and the save was quarantined");
    }
    for (auto member = levels->value.MemberBegin(); member != levels->value.MemberEnd(); ++member)
    {
        if (!member->name.IsString() || !member->value.IsObject())
        {
            quarantineInvalidSave();
            return fail("local level progress was invalid and the save was quarantined");
        }
        LevelProgress progress;
        if (!readInt64(member->value, "bestTimeMs", progress.bestTimeMs)
            || !readInt(member->value, "stars", progress.stars)
            || progress.bestTimeMs <= 0 || progress.stars < 1 || progress.stars > 3)
        {
            quarantineInvalidSave();
            return fail("local level progress was invalid and the save was quarantined");
        }
        loaded.levels.emplace(
            std::string(member->name.GetString(), member->name.GetStringLength()),
            progress);
    }

    data_ = std::move(loaded);
    return true;
}

bool ProgressStore::save()
{
    lastError_.clear();
    rapidjson::StringBuffer buffer;
    rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
    writer.StartObject();
    writer.Key("schemaVersion");
    writer.Int(1);
    writer.Key("tutorialComplete");
    writer.Bool(data_.tutorialComplete);
    writer.Key("highestUnlockedLevel");
    writer.Int(data_.highestUnlockedLevel);
    writer.Key("levels");
    writer.StartObject();
    for (const auto& [identifier, progress] : data_.levels)
    {
        writer.Key(identifier.c_str(), static_cast<rapidjson::SizeType>(identifier.size()));
        writer.StartObject();
        writer.Key("bestTimeMs");
        writer.Int64(progress.bestTimeMs);
        writer.Key("stars");
        writer.Int(progress.stars);
        writer.EndObject();
    }
    writer.EndObject();
    writer.Key("settings");
    writer.StartObject();
    writer.Key("reverseSwipe");
    writer.Bool(data_.settings.reverseSwipe);
    writer.Key("musicVolume");
    writer.Double(data_.settings.musicVolume);
    writer.Key("effectsVolume");
    writer.Double(data_.settings.effectsVolume);
    writer.Key("haptics");
    writer.Bool(data_.settings.haptics);
    writer.Key("reducedMotion");
    writer.Bool(data_.settings.reducedMotion);
    writer.EndObject();
    writer.EndObject();

    std::error_code error;
    const auto parent = savePath_.parent_path();
    if (!parent.empty())
        std::filesystem::create_directories(parent, error);
    if (error)
        return fail("unable to create local save directory");

    auto temporary = savePath_;
    temporary += ".tmp";
    {
        std::ofstream output(temporary, std::ios::binary | std::ios::trunc);
        if (!output)
            return fail("unable to create temporary local save");
        output.write(buffer.GetString(), static_cast<std::streamsize>(buffer.GetSize()));
        output.flush();
        if (!output)
            return fail("unable to write temporary local save");
    }

    if (std::rename(temporary.string().c_str(), savePath_.string().c_str()) != 0)
    {
        std::filesystem::remove(temporary, error);
        return fail("unable to atomically replace local save");
    }
    return true;
}

LevelResult ProgressStore::recordCompletion(
    LevelResult result,
    int levelOrder,
    int campaignSize)
{
    auto& progress = data_.levels[result.levelId];
    result.previousBestMs = progress.bestTimeMs;
    result.isNewBest = progress.bestTimeMs == 0 || result.elapsedMs < progress.bestTimeMs;
    if (result.isNewBest)
        progress.bestTimeMs = result.elapsedMs;
    progress.stars = std::max(progress.stars, result.starsEarned);
    data_.highestUnlockedLevel =
        std::max(data_.highestUnlockedLevel, std::min(levelOrder + 1, campaignSize));
    save();
    return result;
}

bool ProgressStore::updateSettings(const Settings& settings)
{
    data_.settings = settings;
    data_.settings.musicVolume = std::clamp(data_.settings.musicVolume, 0.0F, 1.0F);
    data_.settings.effectsVolume = std::clamp(data_.settings.effectsVolume, 0.0F, 1.0F);
    return save();
}

bool ProgressStore::setTutorialComplete(bool complete)
{
    data_.tutorialComplete = complete;
    return save();
}

bool ProgressStore::reset()
{
    data_ = {};
    return save();
}

const ProgressData& ProgressStore::data() const
{
    return data_;
}

bool ProgressStore::isUnlocked(int levelOrder) const
{
    return levelOrder >= 1 && levelOrder <= data_.highestUnlockedLevel;
}

int ProgressStore::totalStars() const
{
    return std::accumulate(
        data_.levels.begin(),
        data_.levels.end(),
        0,
        [](int total, const auto& item) { return total + item.second.stars; });
}

const std::string& ProgressStore::lastError() const
{
    return lastError_;
}

bool ProgressStore::fail(std::string message)
{
    lastError_ = std::move(message);
    return false;
}

void ProgressStore::quarantineInvalidSave()
{
    std::error_code error;
    auto quarantine = savePath_;
    quarantine += ".invalid";
    std::filesystem::remove(quarantine, error);
    error.clear();
    std::filesystem::rename(savePath_, quarantine, error);
    data_ = {};
}
}  // namespace evermaze
