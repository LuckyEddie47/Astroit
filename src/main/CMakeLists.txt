# SPDX-FileCopyrightText: 2026 Ed Lee
# SPDX-License-Identifier: GPL-3.0-only

# Main application executable
qt_add_executable(astroit
    main.cpp
    Application.cpp
    Application.h
)

qt_add_qml_module(astroit
    URI Astroit
    VERSION 1.0
    QML_FILES
        ../../resources/qml/main.qml
        ../../resources/qml/Dome.qml
        ../../resources/qml/Pier.qml
        ../../resources/qml/MountAzimuth.qml
        ../../resources/qml/Tube.qml
        ../../resources/qml/ShapePart.qml
        ../../resources/qml/Box.qml
        ../../resources/qml/Cylinder.qml
        ../../resources/qml/Sphere.qml
        ../../resources/qml/Prism.qml
        ../../resources/qml/CornerPrism.qml
        ../../resources/qml/Walls.qml
        ../../resources/qml/ImportedModel.qml
        ../../resources/qml/shapes.js
        ../../resources/qml/CircularGauge.qml
        ../../resources/qml/LevelGauge.qml
        ../../resources/qml/Dashboard.qml
        ../../resources/qml/PhysicalRelationship.qml
        ../../resources/qml/SceneComposer.qml
        ../../resources/qml/SceneNode.qml
        ../../resources/qml/SceneGizmo.qml
        ../../resources/qml/SceneInspector.qml
        ../../resources/qml/ShutterStatus.qml
        ../../resources/qml/Sidebar.qml
        ../../resources/qml/WidgetLoader.qml
        ../../resources/qml/WidgetInspector.qml
        ../../resources/qml/SettingField.qml
        ../../resources/qml/ColorField.qml
        ../../resources/qml/widgets/ValuesWidget.qml
        ../../resources/qml/states.js
        ../../resources/qml/gauge.js
        ../../resources/qml/widgets/WidgetFrame.qml
        ../../resources/qml/widgets/LevelWidget.qml
        ../../resources/qml/widgets/ShutterWidget.qml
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

target_link_libraries(astroit PRIVATE
    astroit-shared
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Quick3D
)

# ready-made observatories, listed by LayoutConfig::readyMadeScenes
file(GLOB SCENE_FILES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/resources/scenes/*.yaml)
qt_add_resources(astroit "scenes"
    PREFIX "/scenes"
    BASE ../../resources/scenes
    FILES ${SCENE_FILES}
)

# window icon, so it shows without an installed desktop file too
qt_add_resources(astroit "app_icon"
    PREFIX "/icons"
    BASE ../../packaging/linux
    FILES ../../packaging/linux/astroit.png
)

target_compile_definitions(astroit PRIVATE
    ASTROIT_VERSION="${PROJECT_VERSION}"
)

# Install
include(GNUInstallDirs)
install(TARGETS astroit
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    COMPONENT monitor
)

if(UNIX AND NOT APPLE)
    # desktop integration, also used by tools/appimage/build-appimage.sh
    set(PACKAGING_DIR ${PROJECT_SOURCE_DIR}/packaging/linux)
    install(FILES ${PACKAGING_DIR}/astroit.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT monitor)
    # astroit.png is rendered from astroit.svg (the command is in the SVG);
    # only the PNG is installed, as appimagetool needs a PNG for the AppImage's own icon
    install(FILES ${PACKAGING_DIR}/astroit.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps COMPONENT monitor)
    install(FILES ${PROJECT_SOURCE_DIR}/config/config.yaml.example
        DESTINATION ${CMAKE_INSTALL_DATADIR}/astroit COMPONENT monitor)
    install(FILES ${PROJECT_SOURCE_DIR}/LICENSE
        DESTINATION ${CMAKE_INSTALL_DOCDIR} COMPONENT monitor)
endif()
