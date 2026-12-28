// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: widgetRoot
    width: 120
    height: 80
    radius: 4
    color: app.darkTheme ? "#2d2d2d" : "white"
    border.color: isSelected ? "blue" : (app.darkTheme ? "#444" : "#ccc")
    border.width: isSelected ? 2 : 1
    
    property string label: "Value"
    property var value: null // null until something is received
    property string propertyLink: ""
    property var mapping: null
    property bool isSelected: false

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 4
        
        Label {
            text: widgetRoot.label
            font.pixelSize: 12
            color: app.darkTheme ? "#aaa" : "#666"
            Layout.fillWidth: true
            elide: Text.ElideRight
        }
        
        Label {
            text: widgetRoot.value === null || widgetRoot.value === undefined ? "\u2014"
                : typeof widgetRoot.value === "number" ? widgetRoot.value.toFixed(2) : widgetRoot.value
            font.pixelSize: 24
            font.bold: true
            color: app.darkTheme ? "white" : "black"
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
        }
    }
}
