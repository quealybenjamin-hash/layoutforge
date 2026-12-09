#include "Generator.hpp"
#include "ObjectIDs.hpp"

#include <Geode/binding/GameObject.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>

#include <algorithm>
#include <random>
#include <set>
#include <utility>
#include <vector>

using namespace geode::prelude;

namespace layoutforge {

namespace {

constexpr float GRID = 30.f;      // one editor cell
constexpr float BASE_Y = 15.f;    // floor row
constexpr float START_X = 315.f;  // centre of cell 0
constexpr int GROUND_FROM = -10;  // floor before cell 0, under the spawn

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

// One section is one buildable idea. The level is a row of these, so every
// part of it has a purpose: rest, jump, climb, orb, pad.
enum class Pattern { Rest, Spikes, Gap, Stairs, Orb, Pad, Blocks };

Pattern pickPattern(Rng& rng, int section, Pattern prev, bool hard, bool easy) {
    // The first section is always flat, and every sixth section is a rest.
    if (section == 0 || section % 6 == 5) return Pattern::Rest;

    // Two jump sections in a row would leave no room to land.
    if (prev == Pattern::Gap || prev == Pattern::Orb || prev == Pattern::Pad) {
        return Pattern::Rest;
    }

    int roll = rng.range(1, 100);
    if (easy) {
        if (roll <= 40) return Pattern::Rest;
        if (roll <= 78) return Pattern::Spikes;
        if (roll <= 94) return Pattern::Gap;
        return Pattern::Blocks;
    }
    if (hard) {
        if (roll <= 10) return Pattern::Rest;
        if (roll <= 30) return Pattern::Spikes;
        if (roll <= 50) return Pattern::Gap;
        if (roll <= 68) return Pattern::Stairs;
        if (roll <= 84) return Pattern::Orb;
        return Pattern::Pad;
    }
    if (roll <= 20) return Pattern::Rest;
    if (roll <= 48) return Pattern::Spikes;
    if (roll <= 70) return Pattern::Gap;
    if (roll <= 86) return Pattern::Stairs;
    if (roll <= 94) return Pattern::Orb;
    return Pattern::Pad;
}

struct Builder {
    LevelEditorLayer* editor = nullptr;
    bool allowHazards = true;
    Stats stats;

    // Cheating a duplicate into a cell is a bug, so every layer keeps its cells.
    std::set<std::pair<int, int>> solid;
    std::set<std::pair<int, int>> hazard;
    std::set<std::pair<int, int>> deco;

    GameObject* place(int cell, int row, int id, std::set<std::pair<int, int>>& layer) {
        if (!editor) return nullptr;
        auto key = std::make_pair(cell, row);
        if (!layer.insert(key).second) return nullptr;
        return editor->createObject(id, cocos2d::CCPoint{START_X + cell * GRID, BASE_Y + row * GRID}, false);
    }

    void block(int cell, int row = 0, int id = ids::block) {
        if (place(cell, row, id, solid)) stats.blocks++;
    }
    void hazardAt(int cell, int row, int id) {
        if (!allowHazards) return;
        if (place(cell, row, id, hazard)) stats.hazards++;
    }
    GameObject* decoNode(int cell, int row, int id) {
        if (solid.count({cell, row}) || deco.count({cell, row})) return nullptr;
        auto object = place(cell, row, id, deco);
        if (object) stats.deco++;
        return object;
    }
};

// Each pattern puts down its own floor, so the sections join without seams.
int buildPattern(Builder& b, Pattern p, int start, bool hard, Rng& rng) {
    switch (p) {
        case Pattern::Rest: {
            for (int i = 0; i < 6; ++i) b.block(start + i);
            return 6;
        }

        case Pattern::Spikes: {
            for (int i = 0; i < 8; ++i) b.block(start + i);
            b.hazardAt(start + 3, 0, ids::spike);
            if (hard) {
                b.hazardAt(start + 4, 0, ids::spike);
                b.hazardAt(start + 6, 0, ids::spikeSmall);
            } else {
                b.hazardAt(start + 5, 0, ids::spikeSmall);
            }
            return 8;
        }

        case Pattern::Gap: {
            int width = hard ? 3 : 2;
            for (int i = 0; i < 8; ++i) {
                bool inGap = i >= 3 && i < 3 + width;
                if (!inGap) b.block(start + i);
            }
            if (hard) {
                // a landing platform above the far edge
                b.block(start + 5, 3, ids::platform);
                b.block(start + 6, 3, ids::platform);
            }
            return 8;
        }

        case Pattern::Stairs: {
            for (int i = 0; i < 10; ++i) b.block(start + i);
            b.block(start + 3, 1);          // step
            b.block(start + 4, 1);          // step
            b.block(start + 4, 2);          // top step, two blocks high
            b.block(start + 6, 4, ids::platform);
            b.block(start + 7, 4, ids::platform);
            b.hazardAt(start + 8, 0, ids::spikeSmall);
            return 10;
        }

        case Pattern::Orb: {
            int width = 3;
            for (int i = 0; i < 9; ++i) {
                bool inGap = i >= 3 && i < 3 + width;
                if (!inGap) b.block(start + i);
            }
            b.hazardAt(start + 4, 3, ids::orbYellow);
            b.block(start + 7, 2, ids::platform);
            return 9;
        }

        case Pattern::Pad: {
            int width = hard ? 4 : 3;
            for (int i = 0; i < 9; ++i) {
                bool inGap = i >= 3 && i < 3 + width;
                if (!inGap) b.block(start + i);
            }
            b.hazardAt(start + 2, 0, ids::padYellow);
            return 9;
        }

        case Pattern::Blocks: {
            for (int i = 0; i < 8; ++i) b.block(start + i);
            b.block(start + 4, 1);
            b.block(start + 4, 2);
            b.hazardAt(start + 2, 0, ids::spikeSmall);
            for (int i = 0; i < rng.range(1, 2); ++i) {
                b.block(start + 6 + i, 1, ids::platform);
            }
            return 8;
        }
    }
    return 6;
}

}

std::optional<Stats> generate(LevelEditorLayer* editor, Options const& options, std::string& error) {
    if (!editor) {
        error = "No level is open in the editor.";
        return std::nullopt;
    }

    Builder b;
    b.editor = editor;
    b.allowHazards = options.obstacles;

    unsigned int seed = options.seed > 0
        ? static_cast<unsigned int>(options.seed)
        : static_cast<unsigned int>(std::random_device{}());
    b.stats.seed = static_cast<int>(seed);
    Rng rng(seed);

    bool hard = options.difficulty == "Hard";
    bool easy = options.difficulty == "Easy";

    // About four cells per second keeps the pace of a normal level.
    int targetCells = std::max(40, options.length * 4);

    // Floor under the spawn point, so the player never falls at the start.
    for (int c = GROUND_FROM; c < 0; ++c) {
        b.block(c);
    }

    std::vector<int> sectionStarts;
    int cell = 0;
    Pattern prev = Pattern::Rest;

    while (cell < targetCells && static_cast<int>(sectionStarts.size()) < 200) {
        Pattern p = pickPattern(rng, static_cast<int>(sectionStarts.size()), prev, hard, easy);
        sectionStarts.push_back(cell);
        cell += buildPattern(b, p, cell, hard, rng);
        prev = p;
    }
    b.stats.sections = static_cast<int>(sectionStarts.size());

    // Finish: a flat run, then an eight block wall that ends the level.
    for (int i = 0; i < 8; ++i) {
        b.block(cell + i);
    }
    for (int row = 0; row < 8; ++row) {
        b.block(cell + 8, row);
    }

    // ---------- decoration ----------
    if (options.mode == Mode::Level) {
        auto const& theme = themeFor(options.theme);

        for (auto const& [c, r] : b.solid) {
            if (r != 0 || c % 2 != 0) continue;
            if (!rng.chance(55)) continue;
            if (auto object = b.decoNode(c, -1, theme.ground)) {
                object->setZOrder(-1);
                object->setScale(rng.range(70, 130) / 100.f);
            }
        }

        for (int start : sectionStarts) {
            if (auto object = b.decoNode(start, 11, theme.structure)) {
                object->setZOrder(-4);
                object->setScale(rng.range(90, 160) / 100.f);
                object->setRotation(rng.range(0, 8) * (rng.chance(50) ? 1 : -1));
            }
        }

        for (int c = GROUND_FROM; c < cell; c += 4) {
            if (!rng.chance(25)) continue;
            if (auto object = b.decoNode(c, 13, theme.accent)) {
                object->setZOrder(-2);
                object->setScale(rng.range(80, 150) / 100.f);
            }
        }
    }

    log::info("LayoutForge: {} sections, {} blocks, {} hazards, {} deco, seed {}, mode {}",
        b.stats.sections, b.stats.blocks, b.stats.hazards, b.stats.deco, b.stats.seed,
        options.mode == Mode::Level ? "level" : "layout");

    return b.stats;
}

}
