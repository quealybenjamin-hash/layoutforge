#include "Generator.hpp"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace layoutforge;

struct Obj {
    int id = 0;
    int x = 0;
    int y = 0;
    std::map<int, std::string> props;
};

static std::vector<std::string> split(const std::string& text, char sep) {
    std::vector<std::string> out;
    size_t start = 0;
    while (true) {
        size_t pos = text.find(sep, start);
        if (pos == std::string::npos) {
            out.push_back(text.substr(start));
            break;
        }
        out.push_back(text.substr(start, pos - start));
        start = pos + 1;
    }
    return out;
}

static void fail(const std::string& why) {
    std::printf("FAIL: %s\n", why.c_str());
    std::exit(1);
}

static std::vector<Obj> parse(const std::string& data, const char* stage) {
    std::vector<Obj> out;
    for (auto& piece : split(data, ';')) {
        if (piece.empty()) continue;

        auto parts = split(piece, ',');
        if (parts.size() % 2 != 0) {
            fail(std::string("odd key/value count in ") + stage + ": " + piece);
        }

        Obj object;
        bool hasId = false, hasX = false, hasY = false;
        for (size_t i = 0; i + 1 < parts.size(); i += 2) {
            int key = std::atoi(parts[i].c_str());
            object.props[key] = parts[i + 1];
            if (key == 1) { object.id = std::atoi(parts[i + 1].c_str()); hasId = true; }
            if (key == 2) { object.x = (int)std::lround(std::atof(parts[i + 1].c_str())); hasX = true; }
            if (key == 3) { object.y = (int)std::lround(std::atof(parts[i + 1].c_str())); hasY = true; }
        }
        if (!hasId || !hasX || !hasY) {
            fail(std::string("object without keys 1, 2 or 3 in ") + stage + ": " + piece);
        }
        out.push_back(object);
    }
    return out;
}

static bool isHazard(int id) {
    return id == 8 || id == 9 || id == 35 || id == 36 || id == 67;
}

struct Built {
    Plan plan;
    std::string layoutData, decoData, trigData;
    std::vector<Obj> layout, deco, trig;
};

static Built build(Mode mode, int seed, int seconds, bool obstacles, bool quiet = false,
                   std::string objects = "") {
    Options o;
    o.mode = mode;
    o.seed = seed;
    o.length = seconds;
    o.obstacles = obstacles;
    o.objects = objects;

    Built out;
    out.plan = plan(o);

    std::string lastStage;
    for (auto& chunk : out.plan.chunks) {
        if (chunk.objects <= 0) fail("chunk with no objects");
        if (chunk.objects > 6) fail("chunk with more than six objects");

        // A chunk must not start in the middle of an object.
        if (!chunk.data.empty() && chunk.data.front() != '1') {
            fail("chunk does not start with a new object: " + chunk.data.substr(0, 20));
        }

        if (chunk.stage == "layout") out.layoutData += chunk.data;
        else if (chunk.stage == "decoration") out.decoData += chunk.data;
        else if (chunk.stage == "triggers") out.trigData += chunk.data;
        else fail("unknown stage: " + chunk.stage);

        if (lastStage == "decoration" && chunk.stage == "layout") fail("layout chunk after decoration");
        if (lastStage == "triggers" && chunk.stage != "triggers") fail("chunk after triggers");
        lastStage = chunk.stage;
    }

    out.layout = parse(out.layoutData, "layout");
    out.deco = parse(out.decoData, "decoration");
    out.trig = parse(out.trigData, "triggers");

    auto& s = out.plan.stats;
    int counted = (int)(out.layout.size() + out.deco.size() + out.trig.size());
    if (counted != s.blocks + s.hazards + s.deco + s.triggers) {
        fail("object count does not match the stats");
    }
    if ((int)out.layout.size() != s.blocks + s.hazards) fail("layout count mismatch");
    if ((int)out.deco.size() != s.deco) fail("decoration count mismatch");
    if ((int)out.trig.size() != s.triggers) fail("trigger count mismatch");

    if (!quiet) {
        std::printf("mode=%s seed=%d sections=%d blocks=%d hazards=%d deco=%d triggers=%d chunks=%d\n",
            mode == Mode::Level ? "level" : "layout", s.seed, s.sections, s.blocks, s.hazards,
            s.deco, s.triggers, (int)out.plan.chunks.size());
    }
    return out;
}

// The whole object string must stay inside the format the game parses.
static void checkFormat(const Built& built) {
    std::string all = built.layoutData + built.decoData + built.trigData;
    if (all.find("nan") != std::string::npos) fail("nan in level string");
    if (all.find("inf") != std::string::npos) fail("inf in level string");
}

static void checkGrid(const Built& built) {
    std::set<std::pair<int, int>> solidSeen;
    std::set<int> floorCells;

    for (auto& o : built.layout) {
        if ((o.x - 315) % 30 != 0) fail("x is not on the grid: " + std::to_string(o.x));
        if ((o.y - 15) % 30 != 0) fail("y is not on the grid: " + std::to_string(o.y));

        if (!isHazard(o.id)) {
            if (!solidSeen.insert({o.x, o.y}).second) {
                fail("two solid objects in one cell: " + std::to_string(o.x) + "," + std::to_string(o.y));
            }
        }
        if (o.id == 1 && o.y == 15) floorCells.insert(o.x);
    }

    int run = 0, worst = 0;
    for (int x = *floorCells.begin(); x <= *floorCells.rbegin(); x += 30) {
        if (floorCells.count(x)) run = 0;
        else worst = std::max(worst, ++run);
    }
    std::printf("widest floor gap: %d cells\n", worst);
    if (worst > 3) fail("gap is not jumpable");
}

int main() {
    auto layout = build(Mode::Layout, 7, 45, true);
    if (!layout.trig.empty()) fail("layout mode added triggers");
    if (!layout.deco.empty()) fail("layout mode added decoration");
    if (layout.plan.stats.hazards == 0) fail("layout has no hazards");
    if (layout.plan.stats.sections < 5) fail("too few sections");

    auto level = build(Mode::Level, 7, 45, true);
    if (level.plan.stats.deco == 0) fail("level mode has no decoration");
    if (level.plan.stats.triggers == 0) fail("level mode has no triggers");
    if (level.plan.stats.blocks != layout.plan.stats.blocks) fail("decoration changed the layout");
    if (level.plan.stats.hazards != layout.plan.stats.hazards) fail("decoration changed the hazards");

    auto calm = build(Mode::Level, 7, 45, false, true);
    if (calm.plan.stats.hazards != 0) fail("hazards with obstacles off");
    for (auto& o : calm.layout) {
        if (isHazard(o.id)) fail("hazard placed with obstacles off");
    }

    auto again = build(Mode::Level, 7, 45, true, true);
    if (again.layoutData != level.layoutData) fail("not deterministic");
    if (again.trigData != level.trigData) fail("triggers not deterministic");

    auto other = build(Mode::Level, 8, 45, true, true);
    if (other.layoutData == level.layoutData) fail("seed has no effect");

    checkFormat(level);
    checkGrid(level);

    // Color trigger: 23 is the channel. The background must be set.
    bool sawBackground = false;
    bool sawPulse = false;
    bool sawMove = false;
    bool sawAlpha = false;
    for (auto& t : level.trig) {
        if (t.id == 899 && t.props.count(23) && t.props[23] == "1000") sawBackground = true;
        if (t.id == 1006) {
            if (!t.props.count(51)) fail("pulse without a target channel");
            if (!t.props.count(45) || !t.props.count(46) || !t.props.count(47)) fail("pulse without timing");
            sawPulse = true;
        }
        if (t.id == 901) {
            if (!t.props.count(51) || t.props[51] != "10") fail("move trigger without the pillar group");
            if (!t.props.count(28) || !t.props.count(29)) fail("move trigger without an offset");
            if (!t.props.count(10) || !t.props.count(30)) fail("move trigger without duration or easing");
            sawMove = true;
        }
        if (t.id == 1007) {
            if (!t.props.count(51) || t.props[51] != "10") fail("alpha trigger without the pillar group");
            if (!t.props.count(35)) fail("alpha trigger without opacity");
            if (!t.props.count(10)) fail("alpha trigger without duration");
            sawAlpha = true;
        }
    }
    if (!sawBackground) fail("no color trigger for the background");
    if (!sawPulse) fail("no pulse trigger");
    if (!sawMove) fail("no move trigger");
    if (!sawAlpha) fail("no alpha trigger");

    // Decoration: every piece has a color channel, and the pillars share a group.
    bool sawGroup = false;
    for (auto& d : level.deco) {
        if (!d.props.count(21)) fail("decoration without a color channel");
        if (d.props.count(57) && d.props[57] == "10") sawGroup = true;
    }
    if (!sawGroup) fail("no decoration in the pillar group");

    // Extra object IDs from the settings replace the ground pool.
    auto custom = build(Mode::Level, 7, 45, true, true, "467,468");
    bool saw467 = false, saw468 = false;
    for (auto& d : custom.deco) {
        if (d.id == 467) saw467 = true;
        if (d.id == 468) saw468 = true;
    }
    if (!saw467 || !saw468) fail("extra decoration objects were not placed");
    if (custom.layoutData != level.layoutData) fail("extra objects changed the layout");

    // The build paces one object per chunk.
    for (auto& c : level.plan.chunks) {
        if (c.objects != 1) fail("a chunk does not hold one object");
    }

    std::printf("OK\n");
    return 0;
}
