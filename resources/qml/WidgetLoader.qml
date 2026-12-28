// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick

// Shows a widget of the Dashboard or the sidebar, and works out what it displays. In the
// Dashboard editor it can be selected, and resized by its corner; otherwise clicking it
// highlights its controller.
Loader {
    id: widgetLoader
    property string widgetId: ""
    property var widgets: [] // layout.widgets or layout.sidebar, whichever has it

    readonly property var widgetData: widgets.find(w => w.id === widgetId) || ({ "type": "", "label": "" })
    readonly property bool editing: app.editorMode && app.showDashboard
    readonly property bool selected: editing && selectedWidgetId === widgetId

    property size resized: Qt.size(0, 0) // while its corner is being dragged
    readonly property alias resizing: corner.pressed
    readonly property real wantedWidth: resized.width || widgetData.width || (item ? item.implicitWidth : 0)
    readonly property real wantedHeight: resized.height || widgetData.height || (item ? item.implicitHeight : 0)

    source: widgetData.type ? "widgets/" + widgetData.type + "Widget.qml" : ""
    onLoaded: item.source = widgetLoader

    // "<Controller>.<Property>"; for a list of values, the first of them
    readonly property string link: widgetData.property || (widgetData.properties || [])[0] || ""
    readonly property var linkParts: link ? link.split('.') : []
    readonly property var controller: linkParts.length === 2 ? app.getController(linkParts[0]) : null
    readonly property bool focused: !app.editorMode && !!controller && focusedController === controller.name

    // Parsed value of a link; for a property added in capabilities.yaml, the reply to its
    // command. undefined until something is received.
    function valueOf(link) {
        let parts = link.split('.')
        let source = parts.length === 2 ? app.getController(parts[0]) : null
        if (!source) return undefined
        let values = source.values
        if (values[parts[1]] !== undefined) return values[parts[1]]
        let command = caps ? caps.getProperty(parts[0], parts[1]).command : ""
        return command ? values[command] : undefined
    }
    readonly property var rawValue: valueOf(link)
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
    opacity: controller && controller.stale && !(item && item.showsStale) ? staleOpacity : 1.0

    TapHandler {
        enabled: widgetLoader.editing || widgetLoader.controller !== null
        onTapped: {
            if (widgetLoader.editing) selectedWidgetId = widgetLoader.widgetId
            else toggleFocus(widgetLoader.controller.name)
        }
    }
    HoverHandler {
        enabled: widgetLoader.editing || widgetLoader.controller !== null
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
            // measured in the window: the widget itself may move as it changes size
            onPressed: (mouse) => {
                start = mapToItem(null, mouse.x, mouse.y)
                startSize = Qt.size(widgetLoader.width, widgetLoader.height)
            }
            onPositionChanged: (mouse) => {
                let now = mapToItem(null, mouse.x, mouse.y)
                widgetLoader.resized = Qt.size(Math.max(60, Math.round(startSize.width + now.x - start.x)),
                                               Math.max(40, Math.round(startSize.height + now.y - start.y)))
            }
            onReleased: {
                let size = widgetLoader.resized
                if (size.width > 0)
                    layout.updateWidget(widgetLoader.widgetId, { "width": size.width, "height": size.height })
                widgetLoader.resized = Qt.size(0, 0)
            }
            onCanceled: widgetLoader.resized = Qt.size(0, 0)
            Rectangle { anchors.fill: parent; color: "#2a82da" }
        }
    }
}
