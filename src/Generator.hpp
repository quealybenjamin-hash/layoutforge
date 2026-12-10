#pragma once

#include <string>
#include <vector>

namespace layoutforge {

enum class Mode {
    Layout,   // level with no decoration
    Level,    // level plus the decoration and trigger pass
};

struct Options {
    int length = 45;                 // seconds
    std::string difficulty = "Normal";
    std::string theme = "Tech";
    bool obstacles = true;
    std::string objects;   // extra decoration IDs, any object in the game
    int seed = 0;                    // 0 = random seed
    Mode mode = Mode::Level;
};

struct Stats {
    int blocks = 0;
    int hazards = 0;
    int deco = 0;
    int triggers = 0;
    int sections = 0;
    int seed = 0;
};

// One piece of the level, ready to hand to LevelEditorLayer::createObjectsFromString.
struct Chunk {
    std::string data;    // level-string objects, separated by ';'
    int objects = 0;
    std::string stage;   // "layout", "decoration" or "triggers"
};

struct Plan {
    std::vector<Chunk> chunks;
    Stats stats;
};

// Builds the whole level in memory. No editor needed, so it is easy to test.
Plan plan(Options const& options);

}
