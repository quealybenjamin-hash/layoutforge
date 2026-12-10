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
constexpr int accentChannel = 2;   // front decoration
constexpr int bgDecoChannel = 3;   // decoration behind the level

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

// The background pillars all use this group, so one trigger can move them.
constexpr int decoGroup = 10;

// Move trigger on the pillar group: it drifts up and down all level.
constexpr float moveX = 0.f;
constexpr float moveY = 22.f;
constexpr float moveSeconds = 6.f;
constexpr float moveEasing = 2.f;   // 0 = none, 1 = ease in, 2 = ease out, 3 = in-out

// Alpha trigger on the same group: the pillars start faded, then settle in.
constexpr float decoOpacity = 0.65f;
constexpr float alphaSeconds = 3.f;

}
