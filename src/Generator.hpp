#pragma once

#include <Geode/Geode.hpp>

#include <optional>
#include <string>

class LevelEditorLayer;

namespace layoutforge {

enum class Mode {
    Layout,   // level with no decoration
    Level,    // level plus the decoration pass
};

struct Options {
    int length = 45;                 // seconds
    std::string difficulty = "Normal";
    std::string theme = "Tech";
    bool obstacles = true;
    int seed = 0;                    // 0 = random seed
    Mode mode = Mode::Level;
};

struct Stats {
    int blocks = 0;
    int hazards = 0;
    int deco = 0;
    int sections = 0;
    int seed = 0;
};

// Adds the level to the open editor.
// It only adds objects. It never deletes or moves existing ones.
// Returns no value and fills `error` when the editor is not ready.
std::optional<Stats> generate(LevelEditorLayer* editor, Options const& options, std::string& error);

}
