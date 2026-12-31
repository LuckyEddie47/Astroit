# Astroit

> **Retired, December 2026.** Astroit is no longer developed. Its monitoring, control and
> customisable 3D scene have been replaced by Home Assistant, with a custom integration for
> OCS and OnStepX controllers and a custom 3D dashboard card. The code is kept here for reference.

Cross-platform Qt6/C++ application for monitoring astronomical observatory equipment via MQTT.

## Requirements

- Qt 6.10.3, plus QtMqtt built from source (it is not in the Qt online installer)
- CMake 3.28.3+
- yaml-cpp 0.8.0+
- C++17 compiler (Clang)
- Mosquitto MQTT broker

## Components

- **Main application**: Observatory monitoring GUI
- **Simulator**: Mock MQTT client for testing
- **Shared library**: Common utilities

## Customising

The 3D scene, Dashboard and sidebar are changed in the app. To add your own ready-made
observatories, part types or a changed interface, see [docs/CUSTOMISING.md](docs/CUSTOMISING.md).

## Linux AppImage

```bash
tools/appimage/build-appimage.sh
```

This makes a Release build in `build-appimage/` and writes
`dist/Astroit-<version>-x86_64.AppImage`. On the first run it downloads
[linuxdeploy](https://github.com/linuxdeploy/linuxdeploy) and its Qt plugin into
`build-appimage/tools/`. Qt, QtMqtt, yaml-cpp and the QML imports are bundled. Set
`QT_DIR` if the Qt SDK isn't at `~/Qt/6.10.3/gcc_64`.

The AppImage runs on distributions whose glibc is at least as new as the build machine's.
It reads its settings from `~/.config/astroit/`, as a normal build does. An
example config is inside the image at `usr/share/astroit/config.yaml.example`,
and in this repository at `config/config.yaml.example`. The simulator is not included.

## License

Copyright © 2026 Ed Lee. Astroit is free software, released under the
[GNU General Public License v3.0 only](LICENSE) (`GPL-3.0-only`). Every source file carries
an SPDX header saying so.

It uses Qt, whose QtMqtt and Qt Quick 3D modules are available only under the GPLv3 or a
commercial Qt licence. It also uses yaml-cpp, under the MIT licence.
