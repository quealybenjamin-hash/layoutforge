#pragma once

// Object IDs used by the generator.
// The defaults are common editor objects. Swap any value for the object you
// like, then rebuild. The generator reads this file only, so a new theme is
// just a new list.

namespace layoutforge::ids {

// Layout
constexpr int block = 1;          // solid square block
constexpr int platform = 3;       // thin platform
constexpr int spike = 8;          // spike
constexpr int spikeSmall = 9;     // small spike
constexpr int orbYellow = 36;     // jump orb
constexpr int padYellow = 35;     // jump pad
constexpr int padBlue = 67;       // blue pad
constexpr int endWall = 1;        // wall at the end of the level

// Triggers
constexpr int colorTrigger = 899;
constexpr int pulseTrigger = 1006;

// Decoration pools, one list per theme.
// The RGB values set the background and the accent color of the level.
struct Theme {
    const char* name;
    int ground;      // small ground decoration
    int structure;   // background structure, placed behind the layout
    int accent;      // sparse highlight object
    int bgR, bgG, bgB;
    int accentR, accentG, accentB;
};

inline constexpr Theme tech{"Tech", 211, 738, 1585, 14, 22, 40, 90, 200, 255};
inline constexpr Theme cave{"Cave", 625, 1035, 706, 22, 18, 26, 190, 120, 255};
inline constexpr Theme sky{"Sky", 284, 753, 1268, 64, 108, 176, 255, 226, 140};
inline constexpr Theme lava{"Lava", 848, 1350, 1030, 38, 10, 8, 255, 120, 40};

}
