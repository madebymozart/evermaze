#include "doctest/doctest.h"

#include "core/CampaignRepository.h"
#include "core/GameSession.h"
#include "core/LlurkerAI.h"
#include "core/MazeGrid.h"
#include "core/MovementController.h"
#include "core/ProgressStore.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace
{
using namespace evermaze;

std::shared_ptr<const MazeGrid> makeTurnMaze()
{
    return std::make_shared<MazeGrid>(
        3,
        2,
        std::vector<std::uint8_t>{
            0, MazeGrid::downMask, 0,
            MazeGrid::rightMask,
            static_cast<std::uint8_t>(
                MazeGrid::upMask | MazeGrid::rightMask | MazeGrid::leftMask),
            MazeGrid::leftMask,
        });
}

std::shared_ptr<const MazeGrid> makeLineMaze()
{
    return std::make_shared<MazeGrid>(
        3,
        1,
        std::vector<std::uint8_t>{
            MazeGrid::rightMask,
            static_cast<std::uint8_t>(MazeGrid::leftMask | MazeGrid::rightMask),
            MazeGrid::leftMask,
        });
}

LevelDefinition levelFor(
    GridPoint player,
    GridPoint exitPoint,
    std::vector<GridPoint> enemies = {})
{
    return {
        "escape-test",
        1,
        1,
        "",
        player,
        exitPoint,
        std::move(enemies),
        20'000,
        10'000,
    };
}

void advance(GameSession& session, double seconds)
{
    const auto steps =
        static_cast<int>(std::llround(seconds / GameSession::fixedStep));
    for (int index = 0; index < steps; ++index)
        session.tick(GameSession::fixedStep);
}

std::optional<std::string> readContentAsset(const std::string& path)
{
    const auto fullPath =
        std::filesystem::path(EVERMAZE_SOURCE_ROOT) / "Content" / path;
    std::ifstream input(fullPath, std::ios::binary);
    if (!input)
        return std::nullopt;
    return std::string(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>());
}

MotionState runReplay(double renderRate)
{
    GameSession session(makeTurnMaze());
    REQUIRE(session.start(levelFor({0, 1}, {1, 0})));
    session.setPlayerSpeed(1.0);

    double accumulator = 0.0;
    int simulationTick = 0;
    while (
        simulationTick < 150
        && (session.state() == SessionState::running
            || session.state() == SessionState::ready))
    {
        accumulator += 1.0 / renderRate;
        while (accumulator + 1.0e-12 >= GameSession::fixedStep
               && simulationTick < 150)
        {
            if (simulationTick == 0)
                session.queueTurn(Direction::right);
            if (simulationTick == 15)
                session.queueTurn(Direction::up);
            session.tick(GameSession::fixedStep);
            accumulator -= GameSession::fixedStep;
            ++simulationTick;
        }
    }
    return session.player();
}

Direction directionBetween(GridPoint from, GridPoint to)
{
    if (to.x == from.x && to.y == from.y - 1)
        return Direction::up;
    if (to.x == from.x + 1 && to.y == from.y)
        return Direction::right;
    if (to.x == from.x && to.y == from.y + 1)
        return Direction::down;
    if (to.x == from.x - 1 && to.y == from.y)
        return Direction::left;
    return Direction::none;
}
}

TEST_SUITE("MazeGrid")
{
    TEST_CASE("validates reciprocal connectivity and shortest paths")
    {
        const auto maze = makeTurnMaze();
        std::string error;
        CHECK(maze->isValid(&error));
        CHECK(maze->isJunction({1, 1}));
        CHECK_EQ(maze->shortestPath({0, 1}, {1, 0}).size(), 3);

        const MazeGrid invalid(
            2,
            1,
            {MazeGrid::rightMask, 0});
        CHECK_FALSE(invalid.isValid());
    }

    TEST_CASE("buffers early turns and permits reversal at a cell center")
    {
        MovementController movement;
        const auto turnMaze = makeTurnMaze();
        movement.queueTurn(Direction::up);
        CHECK_EQ(
            movement.resolveAtCell(*turnMaze, {0, 1}, Direction::right),
            Direction::right);
        CHECK_EQ(
            movement.resolveAtCell(*turnMaze, {1, 1}, Direction::right),
            Direction::up);

        movement.queueTurn(Direction::left);
        CHECK_EQ(
            movement.resolveAtCell(*makeLineMaze(), {1, 0}, Direction::right),
            Direction::left);
    }
}

TEST_SUITE("Campaign")
{
    TEST_CASE("loads and validates all 39 authored Escape levels")
    {
        CampaignRepository repository(readContentAsset);
        REQUIRE(repository.load());
        CHECK_EQ(repository.levels().size(), 39);
        CHECK_EQ(repository.levels().front().id, "escape-01");
        CHECK_EQ(repository.levels().back().id, "escape-39");
        for (const auto& level : repository.levels())
        {
            CAPTURE(level.id);
            const auto maze = repository.loadMaze(level);
            REQUIRE_MESSAGE(maze != nullptr, repository.lastError());
            CHECK(maze->isTraversable(level.playerSpawn));
            CHECK(maze->isTraversable(level.exit));
            CHECK_FALSE(maze->shortestPath(level.playerSpawn, level.exit).empty());
        }
    }

    TEST_CASE("a shortest-path replay can complete all 39 levels")
    {
        CampaignRepository repository(readContentAsset);
        REQUIRE(repository.load());
        for (const auto& level : repository.levels())
        {
            const auto maze = repository.loadMaze(level);
            REQUIRE_MESSAGE(maze != nullptr, level.id);
            const auto path = maze->shortestPath(level.playerSpawn, level.exit);
            REQUIRE_MESSAGE(path.size() >= 2, level.id);

            GameSession session(maze);
            REQUIRE_MESSAGE(session.start(level), level.id);
            session.queueTurn(directionBetween(path[0], path[1]));
            std::size_t pathIndex = 0;
            const auto tickLimit = static_cast<int>(path.size() * 90);
            for (int tick = 0;
                 tick < tickLimit && session.state() == SessionState::running;
                 ++tick)
            {
                if (pathIndex + 2 < path.size()
                    && session.player().cell == path[pathIndex]
                    && session.player().progress > 0.0)
                {
                    session.queueTurn(directionBetween(
                        path[pathIndex + 1],
                        path[pathIndex + 2]));
                }
                session.tick(GameSession::fixedStep);
                if (pathIndex + 1 < path.size()
                    && session.player().cell == path[pathIndex + 1])
                {
                    ++pathIndex;
                }
            }
            CHECK_MESSAGE(
                session.state() == SessionState::completed,
                "Shortest-path replay failed for ",
                doctest::String(level.id.c_str()));
        }
    }
}

TEST_SUITE("GameSession")
{
    TEST_CASE("turns from a corridor into a buffered junction")
    {
        GameSession session(makeTurnMaze());
        REQUIRE(session.start(levelFor({0, 1}, {1, 0})));
        session.setPlayerSpeed(1.0);
        session.queueTurn(Direction::right);
        advance(session, 0.25);
        session.queueTurn(Direction::up);
        advance(session, 0.75);
        CHECK_EQ(session.player().cell, GridPoint{1, 1});
        CHECK_EQ(session.player().direction, Direction::up);
        advance(session, 1.0);
        CHECK_EQ(session.state(), SessionState::completed);
        REQUIRE(session.result());
        CHECK_EQ(session.result()->starsEarned, 3);
    }

    TEST_CASE("opposite input reverses on the next legal cell center")
    {
        GameSession session(makeLineMaze());
        REQUIRE(session.start(levelFor({0, 0}, {2, 0})));
        session.setPlayerSpeed(1.0);
        session.queueTurn(Direction::right);
        advance(session, 0.5);
        session.queueTurn(Direction::left);
        advance(session, 0.5);
        CHECK_EQ(session.player().cell, GridPoint{1, 0});
        CHECK_EQ(session.player().direction, Direction::left);
        advance(session, 1.0);
        CHECK_EQ(session.player().cell, GridPoint{0, 0});
        CHECK_EQ(session.state(), SessionState::running);
    }

    TEST_CASE("fails deterministically on Llurker contact")
    {
        GameSession session(makeLineMaze());
        REQUIRE(session.start(levelFor({0, 0}, {2, 0}, {{1, 0}})));
        session.setPlayerSpeed(1.0);
        session.queueTurn(Direction::right);
        for (int index = 0; index < 60 && session.state() == SessionState::running; ++index)
            session.tick(GameSession::fixedStep);
        CHECK_EQ(session.state(), SessionState::failed);
    }

    TEST_CASE("produces identical results at 30, 60, and 120 Hz rendering")
    {
        const auto at30 = runReplay(30.0);
        const auto at60 = runReplay(60.0);
        const auto at120 = runReplay(120.0);
        CHECK_EQ(at30.cell, at60.cell);
        CHECK_EQ(at60.cell, at120.cell);
        CHECK_EQ(at30.direction, at60.direction);
        CHECK_EQ(at60.direction, at120.direction);
        CHECK(at30.progress == doctest::Approx(at60.progress));
        CHECK(at60.progress == doctest::Approx(at120.progress));
    }
}

TEST_SUITE("ProgressStore")
{
    TEST_CASE("persists stars, unlocking, settings, and best times")
    {
        const auto path =
            std::filesystem::temp_directory_path() / "evermaze-progress-test.json";
        std::error_code error;
        std::filesystem::remove(path, error);
        std::filesystem::remove(path.string() + ".invalid", error);

        ProgressStore store(path);
        REQUIRE(store.load());
        auto settings = store.data().settings;
        settings.reverseSwipe = true;
        settings.reducedMotion = true;
        REQUIRE(store.updateSettings(settings));
        auto result = store.recordCompletion(
            {"escape-01", 9'000, 3, 0, false},
            1);
        CHECK(result.isNewBest);
        CHECK_EQ(store.data().highestUnlockedLevel, 2);
        CHECK_EQ(store.totalStars(), 3);

        ProgressStore restored(path);
        REQUIRE(restored.load());
        CHECK(restored.data().settings.reverseSwipe);
        CHECK(restored.data().settings.reducedMotion);
        CHECK_EQ(restored.data().levels.at("escape-01").bestTimeMs, 9'000);
        CHECK(restored.isUnlocked(2));
        std::filesystem::remove(path, error);
    }

    TEST_CASE("quarantines malformed saves and recovers defaults")
    {
        const auto path =
            std::filesystem::temp_directory_path() / "evermaze-invalid-save.json";
        {
            std::ofstream output(path);
            output << "{ definitely not json";
        }
        ProgressStore store(path);
        CHECK_FALSE(store.load());
        CHECK_EQ(store.data().highestUnlockedLevel, 1);
        CHECK(std::filesystem::exists(path.string() + ".invalid"));
        std::error_code error;
        std::filesystem::remove(path.string() + ".invalid", error);
    }
}
