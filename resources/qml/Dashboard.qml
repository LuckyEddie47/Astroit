// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: dashboardRoot
    clip: true

    readonly property int gridStep: 20

    // Changes only when widgets are added or removed, so other edits update them in place
    property var widgetIds: []
    readonly property var widgets: layout ? layout.widgets : []
    onWidgetsChanged: {
        let ids = widgets.map(w => w.id)
        if (JSON.stringify(ids) !== JSON.stringify(widgetIds)) widgetIds = ids
    }

    Rectangle {
        id: background
        anchors.fill: parent
        color: layout.backgroundColor !== "transparent" ? layout.backgroundColor : (app.darkTheme ? "#1a1a1a" : "#f5f5f5")

        Image {
            id: backgroundImage
            anchors.fill: parent
            source: layout.imageUrl(layout.backgroundSource)
            asynchronous: true
            clip: true
            fillMode: ({
                "fit": Image.PreserveAspectFit, "stretch": Image.Stretch, "tile": Image.Tile, "center": Image.Pad
            })[layout.backgroundFill] ?? Image.PreserveAspectCrop
        }

        // Grid background for editor mode
        Canvas {
            anchors.fill: parent
            visible: app.editorMode
            opacity: 0.1
            onPaint: {
                var ctx = getContext("2d");
                ctx.strokeStyle = app.darkTheme ? "white" : "black";
                ctx.lineWidth = 1;
                ctx.beginPath();
                for (var x = 0; x < width; x += dashboardRoot.gridStep) {
                    ctx.moveTo(x, 0);
                    ctx.lineTo(x, height);
                }
                for (var y = 0; y < height; y += dashboardRoot.gridStep) {
                    ctx.moveTo(0, y);
                    ctx.lineTo(width, y);
                }
                ctx.stroke();
            }
        }
    }

    // Clicking an empty place deselects, which brings back the settings of the Dashboard itself
    TapHandler {
        enabled: app.editorMode
        onTapped: (eventPoint) => {
            let hit = dashboardRoot.childAt(eventPoint.position.x, eventPoint.position.y)
            if (hit !== inspector && hit !== editorControls && !(hit && hit.widgetData))
                selectedWidgetId = ""
        }
    }

    Repeater {
        model: dashboardRoot.widgetIds

        WidgetLoader {
            id: placed
            required property string modelData
            widgetId: modelData
            widgets: dashboardRoot.widgets

            function placeX() { return widgetData.x || 0 }
            function placeY() { return widgetData.y || 0 }
            x: placeX()
            y: placeY()
            z: selected ? 1 : 0
            width: wantedWidth
            height: wantedHeight

            DragHandler {
                enabled: app.editorMode && !placed.resizing
                onActiveChanged: {
                    if (active) {
                        selectedWidgetId = placed.widgetId
                    } else {
                        let step = layout.snapToGrid ? dashboardRoot.gridStep : 1
                        layout.updateWidget(placed.widgetId, { "x": Math.round(placed.x / step) * step, "y": Math.round(placed.y / step) * step })
                        // dragging replaced these bindings
                        placed.x = Qt.binding(placed.placeX)
                        placed.y = Qt.binding(placed.placeY)
                    }
                }
            }
        }
    }

    // Editor Controls
    RowLayout {
        id: editorControls
        z: 2 // above a selected widget
        anchors.top: parent.top
        anchors.right: app.editorMode ? inspector.left : parent.right // it would cover them
        anchors.margins: 10
        spacing: 10

        Button {
            text: app.editorMode ? qsTr("Exit Editor") : qsTr("Edit Dashboard")
            onClicked: {
                app.editorMode = !app.editorMode
                if (!app.editorMode) app.saveLayout()
            }
        }

        Button {
            visible: app.editorMode
            text: qsTr("Add Widget")
            onClicked: libraryDrawer.open()
        }
    }

    WidgetInspector {
        id: inspector
        z: 2
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        visible: app.editorMode
        imageError: backgroundImage.status === Image.Error ? qsTr("The image can't be shown: %1").arg(layout.backgroundSource) : ""
    }

    // Widget Library
    Drawer {
        id: libraryDrawer
        width: 220
        height: parent.height
        edge: Qt.LeftEdge

        function add(type, label) {
            let id = "widget_" + Date.now()
            let config = { "id": id, "type": type, "label": label }
            if (type === "Shutter") config.property = "Observatory.Shutter"
            if (type === "Values") {
                config.label = "Telescope"
                config.properties = caps.allPropertyLinks.filter(link => link.startsWith("Telescope."))
            }
            if (placeCombo.currentIndex === 1) {
                layout.addSidebarWidget(config)
            } else {
                config.x = 40
                config.y = 60
                layout.addWidget(config)
            }
            selectedWidgetId = id
            close()
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 10

            Label {
                text: qsTr("Add a widget to:")
                font.bold: true
            }
            ComboBox {
                id: placeCombo
                Layout.fillWidth: true
                model: [qsTr("Dashboard"), qsTr("Sidebar")]
            }
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: [
                    { name: qsTr("Numeric"), type: "Numeric" },
                    { name: qsTr("List of values"), type: "Values" },
                    { name: qsTr("Analog Gauge"), type: "Analog" },
                    { name: qsTr("Level Gauge"), type: "Level" },
                    { name: qsTr("Binary Indicator"), type: "Binary" },
                    { name: qsTr("Shutter"), type: "Shutter" }
                ]
                delegate: ItemDelegate {
                    required property var modelData
                    width: ListView.view.width
                    text: modelData.name
                    onClicked: libraryDrawer.add(modelData.type, modelData.name)
                }
            }
        }
    }
}
