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

// Decoration pools, one list per theme
struct Theme {
    const char* name;
    int ground;      // small ground decoration
    int structure;   // background structure, placed behind the layout
    int accent;      // sparse highlight object
};

inline constexpr Theme tech{"Tech", 211, 738, 1585};
inline constexpr Theme cave{"Cave", 625, 1035, 706};
inline constexpr Theme sky{"Sky", 284, 753, 1268};
inline constexpr Theme lava{"Lava", 848, 1350, 1030};

}
