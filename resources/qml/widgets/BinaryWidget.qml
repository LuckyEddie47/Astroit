// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../states.js" as States

// A light with the state in words. Known states have their own colours; anything else, or a
// widget with its own on/off mapping, is green for on and red for off.
WidgetFrame {
    id: widget
    implicitWidth: 140
    implicitHeight: 60

    readonly property bool known: !!source && source.rawValue !== undefined
    readonly property string stateColor: {
        if (!known) return "#9E9E9E"
        let mapping = source.widgetData.mapping || {}
        return (mapping.type !== "binary" && States.color(String(source.rawValue)))
            || (source.isOn ? "#4CAF50" : "#F44336")
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 12

        Rectangle {
            implicitWidth: Math.min(40, Math.max(12, widget.height - 40))
            implicitHeight: implicitWidth
            radius: width / 2
            color: widget.stateColor
            Behavior on color { ColorAnimation { duration: 200 } }
        }
        ColumnLayout {
            spacing: 2
            Label {
                text: widget.label
                font.bold: true
                color: widget.textColor
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            Label {
                text: widget.known ? widget.reading.text : "\u2014"
                color: widget.textColor
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
        }
    }
}
