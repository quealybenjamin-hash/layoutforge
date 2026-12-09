#pragma once

// Trigger values. Change a number here, rebuild, and the generated level
// uses the new value. The generated triggers are normal editor objects too,
// so you can also select one in the editor and change it by hand.

namespace layoutforge::triggers {

// Color channels. 1000 is the background, 1001 is the ground.
// 1..999 are free channels that objects use for their own color.
constexpr int bgChannel = 1000;
constexpr int groundChannel = 1001;
constexpr int objectChannel = 1;   // layout blocks
constexpr int accentChannel = 2;   // decoration

// Seconds the color change takes. 0 is instant.
constexpr float colorFade = 0.4f;

// Blend the new color with what is behind it.
constexpr bool useBlending = false;

// Pulse trigger timing, in seconds.
constexpr float pulseFadeIn = 0.12f;
constexpr float pulseHold = 0.04f;
constexpr float pulseFadeOut = 0.32f;

// Pulse mode: 0 = color, 1 = HSV shift.
constexpr int pulseMode = 0;

// Place one pulse at every Nth section. 0 turns pulses off.
constexpr int pulseEverySections = 2;

}
