#pragma once

#include <Geode/Geode.hpp>

#include <optional>
#include <string>

class LevelEditorLayer;

namespace layoutforge {

struct Options {
    int length = 45;                 // seconds
    std::string difficulty = "Normal";
    std::string theme = "Tech";
    bool decorate = true;
    bool obstacles = true;
    int seed = 0;                    // 0 = random seed
};

struct Stats {
    int blocks = 0;
    int hazards = 0;
    int deco = 0;
    int seed = 0;
};

// Adds a layout and its decoration to the open level.
// It only adds objects. It never deletes or moves existing ones.
// Returns no value and fills `error` when the editor is not ready.
std::optional<Stats> generate(LevelEditorLayer* editor, Options const& options, std::string& error);

}
