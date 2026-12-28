// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../states.js" as States

// A list of values, of one controller or several
WidgetFrame {
    id: widget
    showsStale: true
    implicitWidth: 220
    implicitHeight: column.implicitHeight + 20

    readonly property var links: settings.properties || []
    // e.g. "ShutterPosition" as "Shutter Position"
    function nameOf(link) { return (link.split('.')[1] || link).replace(/([a-z])([A-Z])/g, "$1 $2") }
    readonly property int nameWidth: links.reduce((width, link) => Math.max(width, nameOf(link).length * 8), 85)

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.margins: 10

        Label {
            Layout.fillWidth: true
            elide: Text.ElideRight
            text: widget.label
            font.bold: true
            color: widget.textColor
        }
        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            visible: text !== ""
            text: widget.source ? staleText(widget.source.controller) : ""
            color: "orange"
            font.italic: true
        }
        Repeater {
            model: widget.links
            delegate: RowLayout {
                id: row
                required property string modelData
                readonly property var parts: modelData.split('.')
                readonly property var controller: app.getController(parts[0])
                readonly property string text: widget.source ? caps.reading(parts[0], parts[1] || "", widget.source.valueOf(modelData)).text : ""
                opacity: controller && controller.stale ? staleOpacity : 1.0
                Label {
                    Layout.preferredWidth: widget.nameWidth
                    text: widget.nameOf(row.modelData) + ":"
                    color: widget.captionColor
                }
                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: row.text
                    color: text === "Error" ? "red" : widget.textColor
                    font.bold: States.color(text) !== ""
                }
            }
        }
    }
}
