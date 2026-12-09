#include "Generator.hpp"
#include "ObjectIDs.hpp"
#include "Triggers.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace layoutforge {

namespace {

constexpr float GRID = 30.f;      // one editor cell
constexpr float BASE_Y = 15.f;    // floor row
constexpr float START_X = 315.f;  // centre of cell 0
constexpr int START_CELL = -18;   // floor before cell 0, under the spawn
constexpr int CHUNK = 6;          // objects per placed chunk

std::string fnum(float value) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    std::string text(buffer);
    while (text.size() > 1 && text.back() == '0') text.pop_back();
    if (!text.empty() && text.back() == '.') text.pop_back();
    return text;
}

int px(int cell) {
    return static_cast<int>(std::lround(START_X + cell * GRID));
}

int py(int row) {
    return static_cast<int>(std::lround(BASE_Y + row * GRID));
}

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

// Writes GD level-string objects: "1,id,2,x,3,y,<key>,<value>..."
struct Emitter {
    std::string data;
    int count = 0;

    void add(int id, int x, int y, std::string const& extra) {
        if (count) data += ';';
        data += "1,";
        data += std::to_string(id);
        data += ",2," + std::to_string(x);
        data += ",3," + std::to_string(y);
        data += extra;
        count++;
    }
};

// One section is one buildable idea. The level is a row of these, so every
// part of it has a purpose: rest, jump, climb, orb, pad.
enum class Pattern { Rest, Spikes, Gap, Stairs, Hop, Orb, Pad, Wall };

Pattern pickPattern(Rng& rng, int section, Pattern prev, bool hard, bool easy) {
    // The first section is flat, and every fifth section is a rest.
    if (section == 0 || section % 5 == 4) return Pattern::Rest;

    // A jump pattern needs floor after it, or there is nowhere to land.
    if (prev == Pattern::Gap || prev == Pattern::Hop || prev == Pattern::Orb || prev == Pattern::Pad) {
        return Pattern::Rest;
    }

    int roll = rng.range(1, 100);
    if (easy) {
        if (roll <= 42) return Pattern::Rest;
        if (roll <= 78) return Pattern::Spikes;
        if (roll <= 94) return Pattern::Gap;
        return Pattern::Wall;
    }
    if (hard) {
        if (roll <= 8) return Pattern::Rest;
        if (roll <= 26) return Pattern::Spikes;
        if (roll <= 46) return Pattern::Gap;
        if (roll <= 62) return Pattern::Stairs;
        if (roll <= 78) return Pattern::Hop;
        if (roll <= 90) return Pattern::Orb;
        return Pattern::Pad;
    }
    if (roll <= 18) return Pattern::Rest;
    if (roll <= 44) return Pattern::Spikes;
    if (roll <= 64) return Pattern::Gap;
    if (roll <= 78) return Pattern::Stairs;
    if (roll <= 88) return Pattern::Hop;
    if (roll <= 95) return Pattern::Orb;
    return Pattern::Pad;
}

struct Builder {
    Emitter layout;
    Emitter deco;
    Emitter trig;

    // Every layer keeps its cells, so nothing is ever built on top of itself.
    std::set<std::pair<int, int>> solid;
    std::set<std::pair<int, int>> hazard;
    std::set<std::pair<int, int>> decoUsed;

    int lastHazard = -1000;
    bool allowHazards = true;
    bool decorate = false;
    Stats stats;

    void block(int cell, int row = 0, int id = ids::block) {
        if (!solid.insert({cell, row}).second) return;
        layout.add(id, px(cell), py(row), ",21," + std::to_string(triggers::objectChannel));
        stats.blocks++;
    }

    // Hazards keep three cells of space, so the player always has a beat.
    void hazardAt(int cell, int row, int id) {
        if (!allowHazards) return;
        if (cell - lastHazard < 3) return;
        if (!hazard.insert({cell, row}).second) return;
        layout.add(id, px(cell), py(row), "");
        lastHazard = cell;
        stats.hazards++;
    }

    void decoAt(int cell, int row, int id, float scale, bool flip = false) {
        if (solid.count({cell, row}) || decoUsed.count({cell, row})) return;
        decoUsed.insert({cell, row});
        std::string extra = ",21," + std::to_string(triggers::accentChannel);
        extra += ",32," + fnum(scale);
        if (flip) extra += ",4,1";
        deco.add(id, px(cell), py(row), extra);
        stats.deco++;
    }

    // 899 color trigger: key 23 is the channel, 7/8/9 the color, 10 the fade.
    void colorTriggerAt(int cell, int channel, int r, int g, int b) {
        std::string extra = ",23," + std::to_string(channel);
        extra += ",7," + std::to_string(std::clamp(r, 0, 255));
        extra += ",8," + std::to_string(std::clamp(g, 0, 255));
        extra += ",9," + std::to_string(std::clamp(b, 0, 255));
        extra += ",10," + fnum(triggers::colorFade);
        if (triggers::useBlending) extra += ",17,1";
        trig.add(ids::colorTrigger, px(cell), py(0), extra);
        stats.triggers++;
    }

    // 1006 pulse trigger: 51 is the channel, 52 the target type (0 = channel),
    // 45/46/47 fade in, hold and fade out, 48 the pulse mode.
    void pulseAt(int cell, int channel) {
        std::string extra = ",51," + std::to_string(channel);
        extra += ",52,0";
        extra += ",45," + fnum(triggers::pulseFadeIn);
        extra += ",46," + fnum(triggers::pulseHold);
        extra += ",47," + fnum(triggers::pulseFadeOut);
        extra += ",48," + std::to_string(triggers::pulseMode);
        trig.add(ids::pulseTrigger, px(cell), py(0), extra);
        stats.triggers++;
    }
};

// Each pattern lays its own floor, so the sections join without seams.
int buildPattern(Builder& b, Pattern p, int start, bool hard) {
    switch (p) {
        case Pattern::Rest: {
            for (int i = 0; i < 8; ++i) b.block(start + i);
            return 8;
        }

        case Pattern::Spikes: {
            for (int i = 0; i < 8; ++i) b.block(start + i);
            b.hazardAt(start + 4, 0, ids::spike);
            if (hard) b.hazardAt(start + 7, 0, ids::spikeSmall);
            return 8;
        }

        case Pattern::Gap: {
            int width = 3;
            for (int i = 0; i < 10; ++i) {
                bool inGap = i >= 4 && i < 4 + width;
                if (!inGap) b.block(start + i);
            }
            return 10;
        }

        case Pattern::Stairs: {
            for (int i = 0; i < 10; ++i) b.block(start + i);
            b.block(start + 3, 1);
            b.block(start + 4, 1);
            b.block(start + 5, 2);
            b.block(start + 6, 2);
            b.hazardAt(start + 8, 0, ids::spikeSmall);
            return 10;
        }

        case Pattern::Hop: {
            for (int i = 0; i < 12; ++i) b.block(start + i);
            b.block(start + 4, 3, ids::platform);
            b.block(start + 5, 3, ids::platform);
            b.block(start + 9, 4, ids::platform);
            b.block(start + 10, 4, ids::platform);
            b.hazardAt(start + 7, 0, ids::spike);
            return 12;
        }

        case Pattern::Orb: {
            for (int i = 0; i < 10; ++i) b.block(start + i);
            b.hazardAt(start + 4, 3, ids::orbYellow);
            b.hazardAt(start + 7, 3, ids::orbYellow);
            return 10;
        }

        case Pattern::Pad: {
            for (int i = 0; i < 10; ++i) b.block(start + i);
            b.hazardAt(start + 3, 0, ids::padYellow);
            b.block(start + 6, 4, ids::platform);
            b.block(start + 7, 4, ids::platform);
            return 10;
        }

        case Pattern::Wall: {
            for (int i = 0; i < 8; ++i) b.block(start + i);
            b.block(start + 4, 1);
            b.block(start + 4, 2);
            b.block(start + 5, 1);
            b.block(start + 5, 2);
            b.hazardAt(start + 7, 0, ids::spikeSmall);
            return 8;
        }
    }
    return 8;
}

void splitInto(std::vector<Chunk>& out, Emitter& emitter, std::string const& stage, int perChunk) {
    if (emitter.data.empty()) return;
    emitter.data += ';';

    size_t start = 0;
    while (start < emitter.data.size()) {
        size_t pos = start;
        int count = 0;
        while (pos < emitter.data.size() && count < perChunk) {
            pos = emitter.data.find(';', pos);
            if (pos == std::string::npos) {
                pos = emitter.data.size();
                break;
            }
            ++pos;
            ++count;
        }
        out.push_back(Chunk{emitter.data.substr(start, pos - start), count, stage});
        start = pos;
    }
}

}

Plan plan(Options const& options) {
    Builder b;
    b.allowHazards = options.obstacles;
    b.decorate = options.mode == Mode::Level;

    unsigned int seed = options.seed > 0
        ? static_cast<unsigned int>(options.seed)
        : static_cast<unsigned int>(std::random_device{}());
    b.stats.seed = static_cast<int>(seed);
    Rng rng(seed);

    bool hard = options.difficulty == "Hard";
    bool easy = options.difficulty == "Easy";

    // About four cells per second keeps the pace of a normal level.
    int targetCells = std::max(48, options.length * 4);

    // Floor under the spawn point, so the player never falls at the start.
    for (int c = START_CELL; c < 0; ++c) {
        b.block(c);
    }

    std::vector<int> sectionStarts;
    int cell = 0;
    Pattern prev = Pattern::Rest;

    while (cell < targetCells && static_cast<int>(sectionStarts.size()) < 240) {
        Pattern p = pickPattern(rng, static_cast<int>(sectionStarts.size()), prev, hard, easy);
        sectionStarts.push_back(cell);
        cell += buildPattern(b, p, cell, hard);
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

    if (b.decorate) {
        auto const& theme = themeFor(options.theme);

        // Ground cover sits under the floor line, so it never covers gameplay.
        for (int c = START_CELL + 2; c < cell; c += 3) {
            if (!b.solid.count({c, 0})) continue;
            if (!rng.chance(70)) continue;
            b.decoAt(c, -1, theme.ground, rng.range(80, 140) / 100.f, rng.chance(40));
        }

        // A pylon behind the start of every section gives the level rhythm.
        for (int start : sectionStarts) {
            for (int row = 8; row <= 10; ++row) {
                b.decoAt(start + 1, row, theme.structure, 1.f);
            }
        }

        // Accents stay high in the frame.
        for (int c = START_CELL + 4; c < cell; c += 6) {
            if (!rng.chance(45)) continue;
            b.decoAt(c, 6, theme.accent, rng.range(70, 110) / 100.f, rng.chance(50));
        }

        // Color triggers set the palette once at the start.
        b.colorTriggerAt(START_CELL + 1, triggers::bgChannel, theme.bgR, theme.bgG, theme.bgB);
        b.colorTriggerAt(START_CELL + 2, triggers::groundChannel, theme.bgR / 2, theme.bgG / 2, theme.bgB / 2);
        b.colorTriggerAt(START_CELL + 3, triggers::objectChannel, 200, 210, 220);
        b.colorTriggerAt(START_CELL + 4, triggers::accentChannel, theme.accentR, theme.accentG, theme.accentB);

        // Pulse the accent channel on the beat.
        if (triggers::pulseEverySections > 0) {
            for (size_t i = 0; i < sectionStarts.size(); i += triggers::pulseEverySections) {
                b.pulseAt(sectionStarts[i], triggers::accentChannel);
            }
        }
    }

    Plan out;
    out.stats = b.stats;
    splitInto(out.chunks, b.layout, "layout", CHUNK);
    splitInto(out.chunks, b.deco, "decoration", CHUNK);
    splitInto(out.chunks, b.trig, "triggers", CHUNK);
    return out;
}

}
