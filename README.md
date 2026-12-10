# LayoutForge

A Geode mod for the Geometry Dash editor. One button builds a level, over a few
seconds, in front of you.

## Targets

| Item | Value |
| --- | --- |
| Geometry Dash | 2.2091 |
| Geode | 6.1.0 |
| Android | arm64-v8a (`android64`) |
| Windows | `win` |
| Linux | Windows build, run through Wine or Proton |

Geode has no native Linux build. Geometry Dash has no Linux build either. Linux
players run the Windows game through Wine or Proton, so the Windows build of
this mod is the Linux build.

## Two modes

Tap **FORGE** in the editor. A popup asks which mode you want.

| Button | Result |
| --- | --- |
| **Layout** | The level with no decoration and no triggers. |
| **Level** | The same level, plus decoration and triggers. |

## How the level is built

The generator writes a real Geometry Dash level string, the same format the
editor uses when you paste objects. Each object is placed by ID and position:
`1,<id>,2,<x>,3,<y>,<key>,<value>...`. That is why the triggers below can carry
real values.

The build does not happen in one frame. The plan is cut into chunks of one
object, and the mod places a number of chunks every 0.05 seconds. The number is
computed from the **Min time** and **Max time** settings, so the build always
works for at least the min time and never longer than the max time. The game
stays smooth. A label at the top shows the stage and the percent.

### Sections

| Section | Cells | Contents |
| --- | --- | --- |
| Rest | 6 | Flat floor, no hazards. |
| Spikes | 8 | Floor with a spike, plus a small spike on hard. |
| Gap | 10 | Floor with a 2 cell gap, 3 cells on hard. |
| Stairs | 10 | A two block hill to jump up. |
| Hop | 12 | Two platforms at row 2, a spike between them. |
| Orb | 10 | Two yellow orbs at row 2, in reach of a jump. |
| Pad | 10 | A yellow pad and a landing platform. |
| Wall | 8 | A two block wall with a small spike after it. |

Rules:

- Section 0 is flat, and every fifth section is a rest.
- After a gap, hop, orb or pad section the next one is flat, so there is room
  to land.
- Hazards keep at least three cells of space.
- The floor starts before cell 0, so the player never falls at the spawn.
- The level ends with a flat run and an eight block wall.
- No two solid objects share a cell, and every object is on the 30 unit grid.

## Decoration and triggers

The decoration pass runs only in **Level** mode:

- A ground line under the floor, one object every two cells, from a pool of
  three objects that rotate. This looks like a strip, not a random scatter.
- A four block pillar behind the start of every section. Every pillar is in
  group 10, so one trigger moves all of them.
- Two mid accents per section above the jump height.
- High border accents every twelve cells, to close the frame.
- Nothing is placed on a cell the layout uses.

Triggers run in **Level** mode too:

- Five **color triggers** (899) at the start set the background, the ground,
  the block color, the accent color and the back decoration.
- **Pulse triggers** (1006) on every second section flash the accent channel.
- One **move trigger** (901) drifts the pillar group up by 22 units over 6
  seconds, with ease out.
- One **alpha trigger** (1007) fades the pillar group to 0.65 opacity over 3
  seconds.

The values live in `src/Triggers.hpp`:

| Value | Meaning |
| --- | --- |
| `bgChannel` | color channel for the background (1000) |
| `groundChannel` | color channel for the ground (1001) |
| `objectChannel` | channel the layout blocks use |
| `accentChannel` | channel the decoration uses |
| `colorFade` | seconds the color change takes |
| `pulseFadeIn`, `pulseHold`, `pulseFadeOut` | pulse timing |
| `pulseMode` | 0 = color, 1 = HSV |
| `pulseEverySections` | pulse every Nth section, 0 turns pulses off |
| `bgDecoChannel` | channel the back decoration uses |
| `decoGroup` | group the pillars share (10) |
| `moveY`, `moveSeconds`, `moveEasing` | move trigger travel, time and easing |
| `decoOpacity`, `alphaSeconds` | alpha trigger target and time |

The theme colors are in `src/ObjectIDs.hpp`. Change a number, rebuild, and the
generated level uses it. The generated triggers are normal editor objects, so
you can also select one and edit it by hand.

## Settings

| Setting | Default | Meaning |
| --- | --- | --- |
| Length (seconds) | 45 | How long the generated level is. |
| Difficulty | Normal | Easy, Normal or Hard. Sets gap width and hazard count. |
| Decoration theme | Tech | Tech, Cave, Sky or Lava. |
| Add hazards | on | Spikes, orbs and pads. |
| Extra decoration objects | empty | Object IDs with commas, for example `467,468,469`. Any object works. |
| Min time (seconds) | 10 | The build works for at least this long. |
| Max time (seconds) | 30 | The build never takes longer than this. If max is below min, min wins. |
| Seed | 0 | 0 = new level each time. Any other number rebuilds the same level. |

## Install

### Android

1. Install the Geode 6.1.0 Android launcher and open GD through it once.
2. Copy `layoutforge.generator-android64.geode` to
   `Android/data/com.geode.launcher/files/mods/`.
3. Open GD through the launcher, then enable LayoutForge in the Geode menu.

### Linux (Wine or Proton)

1. Use the Windows installer inside the same Wine or Proton prefix as the game.
2. Add the DLL override to the launch options: `WINEDLLOVERRIDES="xinput1_4=n,b" %command%`.
3. Copy the Windows build of `layoutforge.generator.geode` to `<game folder>/geode/mods/`.

## Build

The workflow in `.github/workflows/build.yml` runs `ci/build.sh` for both
targets. It pulls the official Geode SDK Docker image and builds with the CMake
presets inside it.

```sh
ci/build.sh android64 6.1.0
ci/build.sh win 6.1.0
```

## Tests

`tests/run.sh` needs only g++, because the generator now produces plain text:

```sh
tests/run.sh
```

It checks the level string format, the two modes, grid alignment, duplicate
objects, gap width, determinism, one-object chunks, the color trigger channel,
the pulse timing, the move and alpha triggers, the pillar group and the extra
object IDs.

## API notes

Checked against the Geode 6.1.0 headers and the GD 2.2091 bindings:

- `LevelEditorLayer::createObjectsFromString(std::string const&, bool noUndo, bool noLimit)`
  places a level string. This is the same path as pasting objects.
- `LevelEditorLayer::createObject(int, cocos2d::CCPoint, bool noUndo)` takes three arguments.
- The button uses `ButtonSprite::create(caption, font, texture, scale)`.
- The popup is `geode::createQuickPopup` from `Geode/ui/Popup.hpp`.
- The progress uses `CCNode::schedule(schedule_selector(...), 0.05f)`.
- `mod.json` must say `"geode": "6.1.0"`, not `"v6.1.0"`.

## Layout

```
mod.json                 mod manifest, settings
src/main.cpp             editor button, popup, timed build
src/Generator.*          sections, decoration, triggers, level string
src/Triggers.hpp         trigger values you can change
src/ObjectIDs.hpp        object table and theme colors
tests/                   generator tests, no SDK needed
ci/build.sh              docker build script
```
