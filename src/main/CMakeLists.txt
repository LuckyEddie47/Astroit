# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only

# Main application executable
qt_add_executable(observatory-monitor
    main.cpp
    Application.cpp
    Application.h
)

qt_add_qml_module(observatory-monitor
    URI ObservatoryMonitor
    VERSION 1.0
    QML_FILES
        ../../resources/qml/main.qml
        ../../resources/qml/Dome.qml
        ../../resources/qml/Pier.qml
        ../../resources/qml/MountAzimuth.qml
        ../../resources/qml/Tube.qml
        ../../resources/qml/CircularGauge.qml
        ../../resources/qml/LevelGauge.qml
        ../../resources/qml/Dashboard.qml
        ../../resources/qml/PhysicalRelationship.qml
        ../../resources/qml/SceneComposer.qml
        ../../resources/qml/SceneNode.qml
        ../../resources/qml/SceneGizmo.qml
        ../../resources/qml/SceneInspector.qml
        ../../resources/qml/ShutterStatus.qml
        ../../resources/qml/widgets/AnalogWidget.qml
        ../../resources/qml/widgets/BinaryWidget.qml
        ../../resources/qml/widgets/NumericWidget.qml
    RESOURCES
        ../../resources/models/Dome.gltf
        ../../resources/models/MountAzimuth.gltf
        ../../resources/models/Pier.gltf
        ../../resources/models/Tube.gltf
        ../../resources/qml/meshes/dome_mesh.mesh
        ../../resources/qml/meshes/pier_mesh.mesh
        ../../resources/qml/meshes/mountAzimuth_mesh.mesh
        ../../resources/qml/meshes/tube_mesh.mesh
)

target_link_libraries(observatory-monitor PRIVATE
    observatory-shared
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Quick3D
)

# window icon, so it shows without an installed desktop file too
qt_add_resources(observatory-monitor "app_icon"
    PREFIX "/icons"
    BASE ../../packaging/linux
    FILES ../../packaging/linux/observatory-monitor.png
)

target_compile_definitions(observatory-monitor PRIVATE
    OBSERVATORY_MONITOR_VERSION="${PROJECT_VERSION}"
)

# Install
include(GNUInstallDirs)
install(TARGETS observatory-monitor
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT monitor
)

if(UNIX AND NOT APPLE)
    # desktop integration, also used by tools/appimage/build-appimage.sh
    set(PACKAGING_DIR ${PROJECT_SOURCE_DIR}/packaging/linux)
    install(FILES ${PACKAGING_DIR}/observatory-monitor.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT monitor)
    # observatory-monitor.png is rendered from observatory-monitor.svg (the command is in the SVG);
    # only the PNG is installed, as appimagetool needs a PNG for the AppImage's own icon
    install(FILES ${PACKAGING_DIR}/observatory-monitor.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps COMPONENT monitor)
    install(FILES ${PROJECT_SOURCE_DIR}/config/config.yaml.example
        DESTINATION ${CMAKE_INSTALL_DATADIR}/observatory-monitor COMPONENT monitor)
    install(FILES ${PROJECT_SOURCE_DIR}/LICENSE
        DESTINATION ${CMAKE_INSTALL_DOCDIR} COMPONENT monitor)
endif()
