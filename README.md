# LayoutForge

A Geode mod for the Geometry Dash editor. One button builds a level.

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
| **Layout** | The level with no decoration. |
| **Level** | The same level, plus decoration. |

The popup uses `geode::createQuickPopup`. Button two is the **Level** path.

## How the level is built

The generator does not drop objects at random. It builds the level from
sections, and each section has a job:

| Section | Cells | Contents |
| --- | --- | --- |
| Rest | 6 | Flat floor, no hazards. |
| Spikes | 8 | Floor with one to three spikes. |
| Gap | 8 | Floor with a 2 or 3 cell gap. Hard adds a landing platform. |
| Stairs | 10 | A two block step and a platform above it. |
| Orb | 9 | A gap with a jump orb over it and a landing platform. |
| Pad | 9 | A gap with a yellow pad before it. |
| Blocks | 8 | A two block wall to jump over, plus a platform. |

Rules that keep the level playable:

- Section 0 is always flat, and every sixth section is a rest.
- After a gap, orb or pad section the next one is always flat, so there is
  room to land.
- The floor starts before cell 0, so the player never falls at the spawn.
- The level ends with a flat run and an eight block wall.
- No two solid objects ever share a cell.
- Every object sits on the 30 unit grid.

The decoration pass runs only in **Level** mode. It adds ground cover under the
floor, a background pylon at each section start, and a few accents high in the
frame. All of it goes on negative layers, so it never hides the gameplay.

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

The workflow always uploads `build.log` (`build-log-<target>`) and the `.geode`
file (`geode-build-<target>`).

## API notes

Checked against the Geode 6.1.0 headers and the GD 2.2091 bindings:

- `LevelEditorLayer::createObject(int objectID, cocos2d::CCPoint position, bool noUndo)`
  takes three arguments. Two arguments do not compile.
- The button uses `ButtonSprite::create(caption, font, texture, scale)`.
- `Notification` is `geode::Notification` from `Geode/ui/Notification.hpp`.
- The popup is `geode::createQuickPopup` from `Geode/ui/Popup.hpp`.
- The hook uses `EditorUI::init(LevelEditorLayer*)`, `m_editorLayer` and `deselectAll()`.
- `mod.json` must say `"geode": "6.1.0"`, not `"v6.1.0"`.

## Tests

`tests/generator_test.cpp` builds the generator against small stubs and checks:

- Layout mode adds no decoration, Level mode does.
- Decoration never changes the layout.
- Obstacles off means zero hazard objects.
- A fixed seed rebuilds the same level; a new seed changes it.
- No two solid objects share a cell, and every object is on the grid.
- The widest floor gap is 3 cells.

## Layout

```
mod.json                 mod manifest, settings
CMakeLists.txt           build file
src/main.cpp             editor button, popup, hook
src/Generator.*          section generator and decoration pass
src/ObjectIDs.hpp        object table per theme
ci/build.sh              docker build script
.github/workflows/       android64 and win builds
```
