// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "states.js" as States

// Sidebar panel listing a controller's values. Clicking it highlights the controller's parts
// of the scene, and its gauges.
Rectangle {
    id: panel
    property var controller: null
    // { name: the property, label, optional: only list it once received }
    property var rows: []

    readonly property bool focused: controller !== null && focusedController === controller.name
    implicitHeight: column.implicitHeight + 20
    visible: controller !== null
    color: app.darkTheme ? "#333333" : "white"
    radius: 5
    border.color: focused ? focusColor : "#cccccc"
    border.width: focused ? 3 : 1

    TapHandler { onTapped: toggleFocus(panel.controller.name) }
    HoverHandler { cursorShape: Qt.PointingHandCursor }

    ColumnLayout {
        id: column
        anchors.fill: parent
        anchors.margins: 10

        Label {
            text: panel.controller ? panel.controller.name : ""
            font.bold: true
            color: app.darkTheme ? "white" : "black"
        }
        Label {
            visible: text !== ""
            text: staleText(panel.controller)
            color: "orange"
            font.italic: true
        }
        Repeater {
            model: panel.rows
            delegate: RowLayout {
                required property var modelData
                readonly property string text: reading(panel.controller, modelData.name).text
                visible: !modelData.optional || received(panel.controller, modelData.name)
                opacity: panel.controller && panel.controller.stale ? staleOpacity : 1.0
                Label {
                    Layout.preferredWidth: 85
                    text: modelData.label + ":"
                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                }
                Label {
                    text: parent.text
                    color: parent.text === "Error" ? "red" : (app.darkTheme ? "white" : "black")
                    font.bold: States.color(parent.text) !== ""
                }
            }
        }
    }
}
