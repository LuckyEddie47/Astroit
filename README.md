# Observatory Monitor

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
