# LayoutForge

A Geode mod for the Geometry Dash editor. One button builds a level: the layout
pass first, then the decoration pass.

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

## Status

Both targets build clean in GitHub Actions (run 48428843305, commit `e27ebc0`).
The Android package holds an ARM64 `aarch64` shared object. The Windows package
holds an x86-64 DLL. The mod has not been loaded inside Geometry Dash yet, so
test it on your device.

## What the generator does

1. **Layout pass**: floor blocks, floating platforms, gaps, spikes, pads and orbs.
   Length and hazard density come from the mod settings.
2. **Decoration pass**: ground cover, background structures and sparse accents.
   Each theme (Tech, Cave, Sky, Lava) has its own object list in `src/ObjectIDs.hpp`.
3. **Safety**: the generator only adds objects. It never deletes or moves the
   objects already in your level.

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

Output lands in `build-android64/` and `build-win/`. The workflow always uploads
`build.log` (`build-log-<target>`) and the `.geode` file
(`geode-build-<target>`).

Local builds need Docker. For Android the SDK image carries the NDK.

## API notes

Checked against the Geode 6.1.0 headers and the GD 2.2091 bindings:

- `LevelEditorLayer::createObject(int objectID, cocos2d::CCPoint position, bool noUndo)`
  takes three arguments. Two arguments do not compile.
- The button uses `ButtonSprite::create(caption, font, texture, scale)`.
- `Notification` is `geode::Notification` from `Geode/ui/Notification.hpp`,
  with `NotificationIcon::Success`.
- The hook uses `EditorUI::init(LevelEditorLayer*)`, `m_editorLayer` and `deselectAll()`.
- `mod.json` must say `"geode": "6.1.0"`, not `"v6.1.0"`. The SDK keeps the `v`
  when it shortens the version and the compare fails.

## Tests

The generator logic has its own test: a fixed seed rebuilds the same level, the
decoration and hazard toggles work, and a missing editor is handled.

## Layout

```
mod.json                 mod manifest, settings
CMakeLists.txt           build file
src/main.cpp             editor button + hook
src/Generator.*          layout and decoration passes
src/ObjectIDs.hpp        object table per theme
ci/build.sh              docker build script
.github/workflows/       android64 and win builds
```
