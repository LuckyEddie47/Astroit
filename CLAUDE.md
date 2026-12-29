# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Qt 6.10.3 / C++17 desktop app that monitors observatory equipment (OCS observatory controllers, OnStepX telescope mounts — LX200-style command protocol) over MQTT, with a QML dashboard and a Qt Quick 3D scene of the observatory (Dome, Pier, Mount, Tube) driven by live telemetry.

## Build, run, test

The root `CMakeLists.txt` hardcodes `Qt6_DIR=/home/ed/Qt/6.10.3/gcc_64/lib/cmake/Qt6`. The Qt online-installer SDK does not include QtMqtt: it was built from `github.com/qt/qtmqtt` (tag `v6.10.3`) with that SDK's `bin/qt-cmake` and installed into `~/Qt/6.10.3/gcc_64`, and must be rebuilt the same way if the Qt version changes. yaml-cpp must be installed system-wide. The existing `build/` dir is a Ninja Debug build. When switching Qt versions, reconfigure with `cmake --fresh`, since a stale cache keeps per-module `Qt6*_DIR` paths pointing at the old SDK.

```bash
cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure          # all tests
ctest --test-dir build -R LayoutTests --output-on-failure   # one suite (ConfigTests, LoggerTests, LayoutTests, ParserTests, DeviceStateTests, ControllerValuesTests)
./build/tests/test_layout testFunctionName           # one Qt Test function
```

Executables:
- `./build/src/main/astroit` — GUI (see QML loading below).
- `./build/src/simulator/mqtt-simulator --config config/simulator-ocs.yaml` (or `simulator-onstepx.yaml`) — fake controller that answers commands from the YAML table and sweeps azimuth/altitude. Needs a Mosquitto broker on localhost:1883.

Packaging (Linux only so far): `tools/appimage/build-appimage.sh` builds `dist/Astroit-<version>-x86_64.AppImage` from a Release build in `build-appimage/`, using linuxdeploy plus its Qt plugin (downloaded into `build-appimage/tools/`). It installs only the `monitor` install component (binary, `packaging/linux/` desktop file and PNG icon, example config). The script gives the Qt plugin a symlinked copy of the SDK's plugin folder without `libqtiff.so`, through a qmake wrapper, because that plugin needs `libtiff.so.5`, which Mint 22 / Ubuntu 24.04 lack. The icon PNG is rendered from `packaging/linux/astroit.svg` with Inkscape (command in the SVG) and is also compiled in as the window icon (`:/icons/astroit.png`). Only the PNG is installed, because linuxdeploy otherwise picks the SVG for the AppImage icon and appimagetool rejects it. This machine has AppImageLauncher, which intercepts AppImage launches: set `APPIMAGELAUNCHER_DISABLE=1` to run one directly.

New tests: add a `test_*.cpp` (Qt Test, `QTEST_MAIN`) and register it with `add_executable`/`add_test` in `tests/CMakeLists.txt`; link `astroit-shared`.

## Architecture

Three CMake targets: `astroit-shared` (static lib, `src/shared/`, Qt Core/Mqtt + yaml-cpp, no QML/GUI deps beyond Qt6::Gui), `astroit` (`src/main/`), `mqtt-simulator` (`src/simulator/`, single file). Everything is in namespace `Astroit`.

**Data flow:** `Config` (YAML) → `ControllerManager` creates one `MqttController` (implements `AbstractController`) per enabled controller, each owning an `MqttClient` → `ControllerPoller` periodically sends commands (Application starts it with `startPolling(1000, 5000)`) → responses cached as `CachedValue` and emitted via `dataUpdated(command, value)` → exposed to QML through `ControllerProxy` (per controller) and `ControllerListModel` (QAbstractListModel).

`ControllerProxy::values` is the single source for everything QML displays (sidebar, dashboard widgets, 3D scene): a map of parsed values keyed by property name (`Azimuth`, `Altitude`, `RA`, `Dec`, `Shutter`, `ShutterPosition`, `PierSide`). A key is absent until a valid reply arrives, and kept across disconnects. Replies to other commands are stored raw under the command (`:XX#`), which is how a property added to `capabilities.yaml` is found. Adding a parsed property means mapping its command in `ControllerProxy::onDataUpdated` and listing it in `CapabilityRegistry::setDefaults()`; it only updates if `ControllerPoller` polls the command.

**MQTT protocol:** commands are published to `<prefix>/cmd` (QoS 1); replies arrive on `<prefix>/echo`. `MqttClient` keeps a command queue and pending-command map with timeouts; commands/replies are LX200-style strings like `:DZ#` → `306.640#`. Topic prefix comes from the controller's `prefix` in config.

**Application (`src/main/Application.cpp`)** is the composition root: sets up paths, loads config/capabilities/layout, sets up logging, registers QML types and context properties, then connects and starts polling. QML context properties: `app`, `caps` (CapabilityRegistry), `layout` (LayoutConfig), `valueMappingEngine`, `controllerModel`. Persist changes through `app.saveConfig()` / `app.saveLayout()`.

**Runtime files** live in `QStandardPaths::AppConfigLocation` (`~/.config/astroit/`): `config.yaml` (see `config/config.yaml.example`), `capabilities.yaml` (written with defaults from `CapabilityRegistry::setDefaults()` if missing), `layout.yaml` (if it can't be read, the user is warned and `Application::saveLayout` never replaces it). Logs go to `/var/log/astroit` if writable, else `<AppDataLocation>/logs`; `Logger` is a singleton with size-capped rotation.

**Dashboard / scene builder** (plan in `docs/ROADMAP_GUI_BUILDER.md`):
- `CapabilityRegistry` lists known properties per controller type; widgets and scene nodes bind to a `propertyLink` string of the form `"<ControllerType>.<Property>"`.
- `LayoutConfig` holds 2D `WidgetConfig`s and 3D `SceneNodeConfig`s (parent/child hierarchy, XYZ offset, exactly one degree of freedom `motion` — rotation or linear — driven by a property), validated against the registry.
- Each scene node also has `rotation` ("Reference angle" in the editor: a fixed angle that also turns the motion axis and mounted parts), `modelRotation` ("Model angle": turns only the model, about its hinge point), `size`, `pivot` (hinge point, in the model's own units before `size`: ±0.5 is edge to edge for the basic shapes), `color`, `encloses` (see-through while editing) and `controller` (highlighted along with it; for parts nothing moves, such as the pier). Only values that differ from the default are saved. `SceneNode.qml` applies `size`, `pivot` and `modelRotation` to the model only, so children are not scaled; they are placed from the parent's hinge point.
- Basic shapes `Box`, `Cylinder`, `Sphere`, `Prism`, `CornerPrism`, `Walls` are 1 unit across and share `ShapePart.qml`; generated meshes are in `shapes.js`. In the scene the dome's radius is 1, the telescope attaches at the origin, the ground is at y -0.4, north (azimuth 0) is +z, towards the starting viewpoint, and east is -x. A flap or sliding roof is a shape whose motion follows `Observatory.ShutterPosition` (0 closed, 100 open).
- Imported models (`.glb`/`.gltf`): `Application::importModel` uses `ModelImporter` to copy the file and what it refers to into `<config dir>/models/<name>/`; the scene node's `model` is `models/<name>/<file>`, found through `LayoutConfig::modelUrl`. `ImportedModel.qml` loads it with Qt's `RuntimeLoader` (needs the `assetimporters` plugin, which `build-appimage.sh` adds), centred and scaled to 1 unit along its longest side.
- Users' own files (guide in `docs/CUSTOMISING.md`): part types in `<config dir>/parts/*.qml` (scene `model` `parts/<file>.qml`) and ready-made observatories in `<config dir>/scenes/*.yaml`, listed by `LayoutConfig::partsIn`/`scenesIn`; `saveScene`, `renameScene` (keeps hand-written comments) and `trashScene` manage them. `LayoutConfig::partUrl` is the only way a part's QML is loaded, and allows only built-in names and files directly in `parts/`, so a scene file from someone else can't bring code with it; keep it that way. Basic shapes are registered for these parts as `import Astroit.Shapes`, so their properties are a public interface. A part that can't be loaded is replaced by `ImportedModel.qml`'s red cube, with the reason in the inspector.
- `SceneComposer`/`SceneNode` recreate parts only when the list of ids or their parents changes; other edits must work through bindings on `nodeData`.
- Ready-made observatories are `resources/scenes/*.yaml` (`name`, `description`, and `scene` as in `layout.yaml`), compiled in at `:/scenes`; adding a file is enough to list it in the editor. The dome is `LayoutConfig::setDefaultScene()`.
- `ValueMappingEngine::mapValue` does linear min/max scaling and binary state mapping.
- `CapabilityRegistry::reading` decides how a value is shown (text with units, gauge range), for the sidebar and the Dashboard alike; `CircularGauge`, `LevelGauge` and `ShutterStatus` are shared by both. Colours for states are in `states.js`.
- The sidebar is a second list of the same widgets (`sidebar` in `layout.yaml`; missing means `LayoutConfig::setDefaultSidebar()`, empty means empty). `WidgetLoader.qml` shows a widget and works out its values for both `Sidebar.qml` and `Dashboard.qml`; `WidgetInspector.qml` edits either, with `selectedWidgetId` (in `main.qml`) naming the one selected. Widget ids are unique across both lists.
- Background images are copied to `<config dir>/backgrounds/` by `Application::importBackground` and found through `LayoutConfig::imageUrl`.
- QML side: `Dashboard.qml` + `widgets/` (Values/Analog/Level/Binary/Numeric/Shutter, based on `WidgetFrame.qml`), `SceneComposer.qml` / `SceneNode.qml` / `SceneGizmo.qml` / `SceneInspector.qml` for the 3D editor (toggled by `app.editorMode`).

**QML loading:** `Application::parseArguments` picks the interface folder: `--qml-dir <folder>` if given (no fallback if it fails), else `<bindir>/../resources/qml` if it has `main.qml` (a development build), else the compiled-in copy at `qrc:/qt/qml/Astroit/resources/qml/main.qml` (`LayoutConfig::kModelResourceDir`). It never depends on the working directory. Built-in part types such as `Dome.qml` come from the same folder, and the layout check looks there too. In a development build that folder is `build/src/resources/qml/`, a copy of `resources/qml/` that `qt_add_qml_module` refreshes on each build, so the GUI keeps loading the old QML until `cmake --build build` has run after an edit. To test the compiled-in copy, run a copy of the binary from another folder. Any **new QML file or model/mesh asset must also be added to `qt_add_qml_module` in `src/main/CMakeLists.txt`** to be in the qrc build. Likewise new shared `.cpp` files must be listed in `src/shared/CMakeLists.txt`.

## Notes

- `.zencoder/rules/roadmap.md` tracks project phases. Known tech debt: raw `new` in `MqttClient`.
- `config/logs/` holds log files from earlier runs; it is git-ignored, not source.
- Qt policy `QTP0004` is deliberately `OLD` (CMake prints a deprecation warning). `NEW` generates `qmldir` files with `prefer :/qt/qml/Astroit/` in `build/src/resources/qml/`, which breaks type lookup (e.g. `ShutterStatus unavailable`) because the QML lives outside `src/main/`, and defeats loading QML from disk. Moving to `NEW` needs the QML moved under the module directory. If you flip it back, delete those generated `qmldir` files from the build dir.
- In QML, `caps`, `layout`, `valueMappingEngine` and `controllerModel` are top-level context properties, not members of `app`.
