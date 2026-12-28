// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: dashboardRoot
    
    // Id of the widget selected in the editor, and its current settings
    property string selectedId: ""
    readonly property var selectedWidget: (layout ? layout.widgets : []).find(w => w.id === selectedId) || null

    function updateSelected(config) {
        if (selectedWidget) layout.updateWidget(selectedId, config)
    }

    // Changes only when widgets are added or removed, so other edits update them in place
    property var widgetIds: []
    readonly property var widgets: layout ? layout.widgets : []
    onWidgetsChanged: {
        let ids = widgets.map(w => w.id)
        if (JSON.stringify(ids) !== JSON.stringify(widgetIds)) widgetIds = ids
    }

    // Text field for a setting. Always shows the current one, except while it's being typed in.
    component SettingField: TextField {
        property string shown: ""
        signal edited(string text)
        Layout.fillWidth: true
        selectByMouse: true
        text: shown
        onShownChanged: text = shown
        onEditingFinished: {
            if (text !== shown) edited(text)
            text = shown // the old one again if it wasn't accepted
        }
    }

    Rectangle {
        anchors.fill: parent
        color: layout && layout.backgroundColor !== undefined && layout.backgroundColor !== "transparent" ? layout.backgroundColor : (app.darkTheme ? "#1a1a1a" : "#f5f5f5")
        
        Image {
            anchors.fill: parent
            source: layout && layout.backgroundSource !== undefined ? layout.backgroundSource : ""
            fillMode: Image.PreserveAspectCrop
            visible: layout && layout.backgroundSource !== undefined && layout.backgroundSource !== ""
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
                for (var x = 0; x < width; x += 20) {
                    ctx.moveTo(x, 0);
                    ctx.lineTo(x, height);
                }
                for (var y = 0; y < height; y += 20) {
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
            if (hit !== inspectorPanel && hit !== editorControls && !(hit && hit.widgetData))
                dashboardRoot.selectedId = ""
        }
    }

    // Dynamic Widgets
    Repeater {
        model: dashboardRoot.widgetIds

        Loader {
            id: widgetLoader
            required property string modelData
            readonly property var widgetData: dashboardRoot.widgets.find(w => w.id === modelData) || ({ "type": "", "label": "" })
            readonly property bool selected: app.editorMode && dashboardRoot.selectedId === modelData

            property size resized: Qt.size(0, 0) // while its corner is being dragged
            function placeX() { return widgetData.x || 0 }
            function placeY() { return widgetData.y || 0 }
            x: placeX()
            y: placeY()
            z: selected ? 1 : 0
            width: resized.width || widgetData.width || (item ? item.implicitWidth : 0)
            height: resized.height || widgetData.height || (item ? item.implicitHeight : 0)
            source: widgetData.type ? "widgets/" + widgetData.type + "Widget.qml" : ""
            onLoaded: item.source = widgetLoader

            // "<Controller>.<Property>"
            readonly property var linkParts: widgetData.property ? widgetData.property.split('.') : []
            readonly property var controller: linkParts.length === 2 ? app.getController(linkParts[0]) : null
            readonly property bool focused: !app.editorMode && !!controller && focusedController === controller.name

            // Parsed value by property name; for a property added in capabilities.yaml, the
            // reply to its command. undefined until something is received.
            readonly property var rawValue: {
                if (!controller) return undefined
                let values = controller.values
                if (values[linkParts[1]] !== undefined) return values[linkParts[1]]
                let command = caps ? caps.getProperty(linkParts[0], linkParts[1]).command : ""
                return command ? values[command] : undefined
            }
            readonly property var mapping: widgetData.mapping || ({})
            readonly property bool isOn: rawValue !== undefined
                && valueMappingEngine.mapValue(rawValue, mapping.type === "binary" ? mapping : { "type": "binary" }) === true

            readonly property var reading: read(false)
            readonly property var compactReading: read(true)
            function read(compact) {
                let result
                if (mapping.type === "linear") {
                    // converted by the user, so the property's unit and range no longer apply
                    let value = rawValue === undefined ? undefined : valueMappingEngine.mapValue(rawValue, mapping)
                    result = caps.reading("", "", value, compact)
                    result.min = Math.min(mapping.out_min, mapping.out_max)
                    result.max = Math.max(mapping.out_min, mapping.out_max)
                } else {
                    result = caps.reading(linkParts[0] || "", linkParts[1] || "", rawValue, compact)
                }
                // a scale of the user's own isn't a full circle
                if (widgetData.min !== undefined || widgetData.max !== undefined) result.wraps = false
                if (widgetData.min !== undefined) result.min = widgetData.min
                if (widgetData.max !== undefined) result.max = widgetData.max
                return result
            }

            // dim the widget while its controller's values aren't being updated
            opacity: controller && controller.stale ? 0.4 : 1.0

            DragHandler {
                enabled: app.editorMode && !corner.pressed
                onActiveChanged: {
                    if (active) {
                        dashboardRoot.selectedId = widgetLoader.modelData
                    } else {
                        layout.updateWidget(widgetLoader.modelData, { "x": Math.round(widgetLoader.x), "y": Math.round(widgetLoader.y) })
                        // dragging replaced these bindings
                        widgetLoader.x = Qt.binding(widgetLoader.placeX)
                        widgetLoader.y = Qt.binding(widgetLoader.placeY)
                    }
                }
            }

            // In the editor, selects it; otherwise highlights its controller, as in the sidebar
            TapHandler {
                enabled: app.editorMode || widgetLoader.controller !== null
                onTapped: {
                    if (app.editorMode) dashboardRoot.selectedId = widgetLoader.modelData
                    else toggleFocus(widgetLoader.controller.name)
                }
            }
            HoverHandler {
                enabled: app.editorMode || widgetLoader.controller !== null
                cursorShape: Qt.PointingHandCursor
            }

            // Selection highlight, with a corner to drag to resize it
            Rectangle {
                anchors.fill: parent
                z: 1
                color: "#200000ff"
                visible: widgetLoader.selected
                border.color: "#2a82da"
                border.width: 2

                MouseArea {
                    id: corner
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    width: 16
                    height: 16
                    cursorShape: Qt.SizeFDiagCursor
                    preventStealing: true
                    property point start
                    property size startSize
                    onPressed: (mouse) => {
                        start = mapToItem(dashboardRoot, mouse.x, mouse.y)
                        startSize = Qt.size(widgetLoader.width, widgetLoader.height)
                    }
                    onPositionChanged: (mouse) => {
                        let now = mapToItem(dashboardRoot, mouse.x, mouse.y)
                        widgetLoader.resized = Qt.size(Math.max(60, Math.round(startSize.width + now.x - start.x)),
                                                       Math.max(40, Math.round(startSize.height + now.y - start.y)))
                    }
                    onReleased: {
                        let size = widgetLoader.resized
                        if (size.width > 0)
                            layout.updateWidget(widgetLoader.modelData, { "width": size.width, "height": size.height })
                        widgetLoader.resized = Qt.size(0, 0)
                    }
                    onCanceled: widgetLoader.resized = Qt.size(0, 0)
                    Rectangle { anchors.fill: parent; color: "#2a82da" }
                }
            }
        }
    }

    // Editor Controls
    RowLayout {
        id: editorControls
        z: 2 // above a selected widget
        anchors.top: parent.top
        anchors.right: app.editorMode ? inspectorPanel.left : parent.right // the panel would cover it
        anchors.margins: 10
        spacing: 10
        
        Button {
            text: app.editorMode ? qsTr("Exit Editor") : qsTr("Edit Dashboard")
            onClicked: {
                app.editorMode = !app.editorMode
                if (!app.editorMode) {
                    dashboardRoot.selectedId = ""
                    app.saveLayout()
                }
            }
        }
        
        Button {
            visible: app.editorMode
            text: qsTr("Add Widget")
            onClicked: libraryDrawer.open()
        }
    }

    // Property Inspector (Right Panel)
    Rectangle {
        id: inspectorPanel
        z: 2
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 250
        visible: app.editorMode
        color: app.darkTheme ? "#2d2d2d" : "white"
        border.color: "#444"
        
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 15
            spacing: 15
            
            Label {
                text: dashboardRoot.selectedWidget ? qsTr("Widget Properties") : qsTr("Dashboard Settings")
                font.bold: true
                font.pixelSize: 16
            }
            
            ScrollView {
                id: settingsScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth
                
                ColumnLayout {
                    width: settingsScroll.availableWidth - 14 // room for the scroll bar
                    spacing: 10
                    
                    // Dashboard Global Settings
                    ColumnLayout {
                        visible: !dashboardRoot.selectedWidget
                        width: parent.width
                        spacing: 10

                        Label { text: qsTr("Background Color:") }
                        RowLayout {
                            TextField {
                                id: bgColorField
                                Layout.fillWidth: true
                                text: layout && layout.backgroundColor !== undefined ? layout.backgroundColor : ""
                                placeholderText: "#RRGGBB or name"
                                onEditingFinished: if (layout) layout.backgroundColor = text
                            }
                            Rectangle {
                                width: 20
                                height: 20
                                color: layout && layout.backgroundColor !== undefined ? layout.backgroundColor : "transparent"
                                border.color: "gray"
                            }
                        }

                        Label { text: qsTr("Background Image (URL/Path):") }
                        TextField {
                            Layout.fillWidth: true
                            text: layout && layout.backgroundSource !== undefined ? layout.backgroundSource : ""
                            placeholderText: "file:///path/to/image.jpg"
                            onEditingFinished: if (layout) layout.backgroundSource = text
                        }
                        
                        Button {
                            text: qsTr("Clear Background")
                            Layout.fillWidth: true
                            onClicked: {
                                if (layout) {
                                    layout.backgroundSource = ""
                                    layout.backgroundColor = "transparent"
                                }
                                bgColorField.text = "transparent"
                            }
                        }
                    }

                    // Widget specific settings
                    ColumnLayout {
                        visible: !!dashboardRoot.selectedWidget
                        width: parent.width
                        spacing: 10

                        Label { text: qsTr("Label:") }
                        SettingField {
                            shown: dashboardRoot.selectedWidget ? dashboardRoot.selectedWidget.label : ""
                            onEdited: (text) => dashboardRoot.updateSelected({ "label": text })
                        }

                        Label { text: qsTr("Property:") }
                        ComboBox {
                            Layout.fillWidth: true
                            model: caps ? caps.allPropertyLinks : []
                            readonly property int current: model.indexOf(dashboardRoot.selectedWidget ? dashboardRoot.selectedWidget.property : "")
                            currentIndex: current
                            onCurrentChanged: currentIndex = current
                            onActivated: dashboardRoot.updateSelected({ "property": currentText })
                        }

                        Label { text: qsTr("Size (or drag the corner):") }
                        RowLayout {
                            SettingField {
                                placeholderText: qsTr("Width")
                                shown: dashboardRoot.selectedWidget && dashboardRoot.selectedWidget.width ? String(dashboardRoot.selectedWidget.width) : ""
                                onEdited: (text) => dashboardRoot.updateSelected({ "width": parseFloat(text) || 0 })
                            }
                            SettingField {
                                placeholderText: qsTr("Height")
                                shown: dashboardRoot.selectedWidget && dashboardRoot.selectedWidget.height ? String(dashboardRoot.selectedWidget.height) : ""
                                onEdited: (text) => dashboardRoot.updateSelected({ "height": parseFloat(text) || 0 })
                            }
                        }

                        Label {
                            text: qsTr("Gauge scale, from and to:")
                            visible: scaleRow.visible
                        }
                        RowLayout {
                            id: scaleRow
                            visible: !!dashboardRoot.selectedWidget && ["Analog", "Level"].indexOf(dashboardRoot.selectedWidget.type) >= 0
                            SettingField {
                                placeholderText: qsTr("Automatic")
                                shown: dashboardRoot.selectedWidget && dashboardRoot.selectedWidget.min !== undefined ? String(dashboardRoot.selectedWidget.min) : ""
                                onEdited: (text) => dashboardRoot.updateSelected({ "min": text.trim() === "" ? null : text })
                            }
                            SettingField {
                                placeholderText: qsTr("Automatic")
                                shown: dashboardRoot.selectedWidget && dashboardRoot.selectedWidget.max !== undefined ? String(dashboardRoot.selectedWidget.max) : ""
                                onEdited: (text) => dashboardRoot.updateSelected({ "max": text.trim() === "" ? null : text })
                            }
                        }

                        Label { text: qsTr("Convert the value:") }
                        ComboBox {
                            id: conversionCombo
                            Layout.fillWidth: true
                            model: [qsTr("No"), qsTr("From one range to another")]
                            readonly property int current: dashboardRoot.selectedWidget && dashboardRoot.selectedWidget.mapping.type === "linear" ? 1 : 0
                            currentIndex: current
                            onCurrentChanged: currentIndex = current
                            onActivated: dashboardRoot.updateSelected({ "mapping": { "type": currentIndex === 1 ? "linear" : "none" } })
                        }
                        Label { text: qsTr("From (lowest, highest):"); visible: conversionCombo.currentIndex === 1 }
                        RowLayout {
                            visible: conversionCombo.currentIndex === 1
                            SettingField {
                                placeholderText: qsTr("Lowest")
                                shown: dashboardRoot.selectedWidget ? String(dashboardRoot.selectedWidget.mapping.in_min) : ""
                                onEdited: (text) => { if (!isNaN(parseFloat(text))) dashboardRoot.updateSelected({ "mapping": { "in_min": parseFloat(text) } }) }
                            }
                            SettingField {
                                placeholderText: qsTr("Highest")
                                shown: dashboardRoot.selectedWidget ? String(dashboardRoot.selectedWidget.mapping.in_max) : ""
                                onEdited: (text) => { if (!isNaN(parseFloat(text))) dashboardRoot.updateSelected({ "mapping": { "in_max": parseFloat(text) } }) }
                            }
                        }
                        Label { text: qsTr("To (lowest, highest):"); visible: conversionCombo.currentIndex === 1 }
                        RowLayout {
                            visible: conversionCombo.currentIndex === 1
                            SettingField {
                                placeholderText: qsTr("Lowest")
                                shown: dashboardRoot.selectedWidget ? String(dashboardRoot.selectedWidget.mapping.out_min) : ""
                                onEdited: (text) => { if (!isNaN(parseFloat(text))) dashboardRoot.updateSelected({ "mapping": { "out_min": parseFloat(text) } }) }
                            }
                            SettingField {
                                placeholderText: qsTr("Highest")
                                shown: dashboardRoot.selectedWidget ? String(dashboardRoot.selectedWidget.mapping.out_max) : ""
                                onEdited: (text) => { if (!isNaN(parseFloat(text))) dashboardRoot.updateSelected({ "mapping": { "out_max": parseFloat(text) } }) }
                            }
                        }

                        Button {
                            text: qsTr("Delete Widget")
                            Layout.fillWidth: true
                            palette.button: "red"
                            onClicked: {
                                let id = dashboardRoot.selectedId
                                dashboardRoot.selectedId = ""
                                layout.removeWidget(id)
                            }
                        }
                    }
                }
            }
        }
    }

    // Widget Library (Drawer)
    Drawer {
        id: libraryDrawer
        width: 200
        height: parent.height
        edge: Qt.LeftEdge
        
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 10
            
            Label {
                text: qsTr("Widget Library")
                font.bold: true
            }
            
            ListModel {
                id: widgetLibraryModel
                ListElement { name: "Numeric"; type: "Numeric" }
                ListElement { name: "Analog Gauge"; type: "Analog" }
                ListElement { name: "Level Gauge"; type: "Level" }
                ListElement { name: "Binary Indicator"; type: "Binary" }
                ListElement { name: "Shutter"; type: "Shutter" }
            }
            
            ListView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: widgetLibraryModel
                delegate: ItemDelegate {
                    width: parent.width
                    text: name
                    onClicked: {
                        var id = "widget_" + Date.now()
                        layout.addWidget({
                            "id": id,
                            "type": type,
                            "label": name,
                            "x": 50,
                            "y": 50,
                            "property": type === "Shutter" ? "Observatory.Shutter" : ""
                        })
                        dashboardRoot.selectedId = id
                        libraryDrawer.close()
                    }
                }
            }
        }
    }
}
