#pragma once

// Object IDs used by the generator.
// Any object ID from the game works here. The generator does not need the
// object to be in this list, it simply places what it is given. These tables
// decide what the sections and the decoration are made of.

namespace layoutforge::ids {

// Layout
constexpr int block = 1;          // solid square block
constexpr int platform = 3;       // thin platform
constexpr int spike = 8;          // spike
constexpr int spikeSmall = 9;     // small spike
constexpr int orbYellow = 36;     // jump orb
constexpr int padYellow = 35;     // jump pad
constexpr int endWall = 1;        // wall at the end of the level

// Triggers
constexpr int colorTrigger = 899;
constexpr int moveTrigger = 901;
constexpr int pulseTrigger = 1006;
constexpr int alphaTrigger = 1007;

// Decoration pools. Three ground objects, three structure objects and two
// accents per theme, so the decoration repeats with variation instead of one
// object everywhere.
struct Theme {
    const char* name;
    int ground[3];
    int structure[3];
    int accent[2];
    int bgR, bgG, bgB;
    int accentR, accentG, accentB;
};

inline constexpr Theme tech{"Tech",
    {211, 725, 984}, {738, 740, 1345}, {1585, 1268}, 14, 22, 40, 90, 200, 255};
inline constexpr Theme cave{"Cave",
    {625, 626, 679}, {1035, 1036, 1101}, {706, 1102}, 22, 18, 26, 190, 120, 255};
inline constexpr Theme sky{"Sky",
    {284, 285, 680}, {753, 754, 1100}, {1268, 1102}, 64, 108, 176, 255, 226, 140};
inline constexpr Theme lava{"Lava",
    {848, 849, 985}, {1350, 1351, 1345}, {1030, 1031}, 38, 10, 8, 255, 120, 40};

}
