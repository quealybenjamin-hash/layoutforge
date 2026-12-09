#include "Generator.hpp"
#include "ObjectIDs.hpp"

#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

#include <algorithm>
#include <random>

using namespace geode::prelude;

namespace layoutforge {

namespace {

constexpr float GRID = 30.f;       // one editor unit
constexpr float GROUND_Y = 15.f;   // bottom row of blocks
constexpr float CAM_LIMIT = 430.f; // objects above this are rarely seen

struct Rng {
    std::mt19937 engine;
    explicit Rng(unsigned int seed) : engine(seed) {}

    int range(int lo, int hi) {
        if (hi <= lo) return lo;
        std::uniform_int_distribution<int> dist(lo, hi);
        return dist(engine);
    }
    bool chance(int percent) { return range(1, 100) <= percent; }
};

ids::Theme const& themeFor(std::string const& name) {
    if (name == "Cave") return ids::cave;
    if (name == "Sky") return ids::sky;
    if (name == "Lava") return ids::lava;
    return ids::tech;
}

// GD 2.2091: LevelEditorLayer::createObject(int, CCPoint, bool noUndo).
// noUndo = false keeps the object in the editor undo history.
GameObject* place(LevelEditorLayer* editor, int objectID, cocos2d::CCPoint position) {
    if (!editor) return nullptr;
    auto object = editor->createObject(objectID, position, false);
    if (object) {
        object->setPosition(position);
    }
    return object;
}

}

std::optional<Stats> generate(LevelEditorLayer* editor, Options const& options, std::string& error) {
    if (!editor) {
        error = "No level is open in the editor.";
        return std::nullopt;
    }

    Stats stats;

    // A fixed seed builds the same level again. 0 means "surprise me".
    unsigned int seed = options.seed > 0
        ? static_cast<unsigned int>(options.seed)
        : static_cast<unsigned int>(std::random_device{}());
    stats.seed = static_cast<int>(seed);
    Rng rng(seed);

    bool hard = options.difficulty == "Hard";
    bool easy = options.difficulty == "Easy";

    int units = std::max(12, options.length * 4);   // about 4 cells per second
    int gapChance = hard ? 45 : (easy ? 12 : 25);
    int hazardChance = hard ? 55 : (easy ? 15 : 32);

    // ---------- pass 1: layout ----------
    for (int x = 0; x < units; ++x) {
        float px = 300.f + x * GRID;   // start after the spawn trigger

        int rows = 1;
        if (rng.chance(18)) rows = 2;
        if (hard && rng.chance(10)) rows = 3;

        for (int row = 0; row < rows; ++row) {
            if (place(editor, ids::block, {px, GROUND_Y + row * GRID})) {
                stats.blocks++;
            }
        }

        // Floating platforms make the layout less flat.
        if (rng.chance(14)) {
            int height = rng.range(3, 6);
            for (int i = 0; i < 2; ++i) {
                if (place(editor, ids::platform, {px + i * GRID, GROUND_Y + height * GRID})) {
                    stats.blocks++;
                }
            }
        }

        // Gaps on the floor: the player must jump.
        if (options.obstacles && rng.chance(gapChance)) {
            int width = rng.range(1, hard ? 3 : 2);
            for (int i = 0; i < width; ++i) {
                if (place(editor, ids::spike, {px + i * GRID, GROUND_Y})) {
                    stats.hazards++;
                }
            }
            x += width;
        }

        // Ceiling spikes force a low route.
        if (options.obstacles && rng.chance(hazardChance / 2)) {
            if (place(editor, ids::spikeSmall, {px, GROUND_Y + 7 * GRID})) {
                stats.hazards++;
            }
        }

        // Pads and orbs give the jump sections a rhythm.
        if (options.obstacles && rng.chance(12)) {
            int id = rng.chance(60) ? ids::padYellow : ids::padBlue;
            if (place(editor, id, {px, GROUND_Y})) stats.hazards++;
        }
        if (options.obstacles && rng.chance(10)) {
            if (place(editor, ids::orbYellow, {px, GROUND_Y + 3 * GRID})) stats.hazards++;
        }
    }

    // A wall marks the end so the level has a clear finish line.
    float endX = 300.f + units * GRID;
    for (int row = 0; row < 8; ++row) {
        if (place(editor, ids::endWall, {endX, GROUND_Y + row * GRID})) stats.blocks++;
    }

    // ---------- pass 2: decoration ----------
    if (options.decorate) {
        auto const& theme = themeFor(options.theme);

        for (int x = 0; x < units; x += 2) {
            float px = 300.f + x * GRID;

            // Ground cover sits just below the floor line.
            if (rng.chance(55)) {
                auto object = place(editor, theme.ground, {px, GROUND_Y - GRID * 1.2f});
                if (object) {
                    object->setZOrder(-1);
                    object->setScale(rng.range(70, 130) / 100.f);
                    stats.deco++;
                }
            }

            // Background structures give the level depth.
            if (rng.chance(30)) {
                float height = GROUND_Y + rng.range(2, 9) * GRID;
                auto object = place(editor, theme.structure, {px, height});
                if (object) {
                    object->setZOrder(-4);
                    object->setScale(rng.range(90, 200) / 100.f);
                    object->setRotation(rng.range(0, 15) * (rng.chance(50) ? 1 : -1));
                    stats.deco++;
                }
            }

            // Accents sit high in the frame and stay sparse on purpose.
            if (rng.chance(18)) {
                auto object = place(editor, theme.accent, {px, CAM_LIMIT - rng.range(0, 90)});
                if (object) {
                    object->setZOrder(-2);
                    object->setScale(rng.range(80, 160) / 100.f);
                    stats.deco++;
                }
            }
        }
    }

    log::info("LayoutForge: {} blocks, {} hazards, {} decorations, seed {}",
        stats.blocks, stats.hazards, stats.deco, stats.seed);

    return stats;
}

}
