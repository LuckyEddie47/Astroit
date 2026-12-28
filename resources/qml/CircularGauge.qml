// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import "gauge.js" as Gauge

// Dial for a number: a full circle if the scale wraps round (azimuth, RA), otherwise three
// quarters of one. Everything scales with its size.
Item {
    id: root
    property var reading: ({}) // see CapabilityRegistry::reading; use a compact one
    property string label: ""
    property color needleColor: "red"
    property color scaleColor: "#333333"
    property bool focused: false // highlighted along with its controller's scene parts

    implicitWidth: 180
    implicitHeight: 180

    readonly property real minValue: reading.min !== undefined ? reading.min : 0
    readonly property real maxValue: reading.max > minValue ? reading.max : minValue + 1
    readonly property bool wraps: reading.wraps === true
    readonly property real range: maxValue - minValue
    readonly property real sweep: wraps ? 360 : 270
    readonly property real startAngle: wraps ? 0 : -135
    readonly property real step: Gauge.step(range, wraps ? 12 : 8)
    readonly property bool hasValue: typeof reading.value === "number"

    // later: once everything above has caught up with the new reading
    onReadingChanged: Qt.callLater(moveNeedle)
    onRangeChanged: placed = false
    onSweepChanged: placed = false

    property bool placed: false // the first value is shown at once
    function moveNeedle() {
        if (!hasValue) return
        let part = (reading.value - minValue) / range
        if (!wraps) part = Math.max(0, Math.min(1, part))
        let change = startAngle + part * sweep - needle.rotation
        if (wraps) change -= 360 * Math.round(change / 360) // the short way: 359 to 1 is 2 degrees
        if (Math.abs(change) < 0.01) return
        turn.stop()
        if (placed) {
            turn.to = needle.rotation + change
            turn.start()
        } else {
            needle.rotation += change
        }
        placed = true
    }

    Item {
        id: dial
        width: 200
        height: 200
        anchors.centerIn: parent
        scale: Math.min(root.width, root.height) / 200

        Rectangle {
            anchors.fill: parent
            radius: width / 2
            color: "#f8f8f8"
            border.color: root.focused ? focusColor : "#dddddd"
            border.width: root.focused ? 5 : 2
        }

        Repeater {
            // when the scale wraps, its last mark would be on top of the first
            model: Math.floor(root.range / root.step + 0.001) + (root.wraps ? 0 : 1)
            delegate: Item {
                width: dial.width
                height: dial.height
                rotation: root.startAngle + index * root.step / root.range * root.sweep

                Rectangle {
                    y: 6
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 2
                    height: 10
                    color: root.scaleColor
                }
                Text {
                    y: 18
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: Gauge.label(root.minValue + index * root.step)
                    font.pixelSize: 11
                    color: root.scaleColor
                    rotation: -parent.rotation
                }
            }
        }

        Item {
            id: needle
            anchors.fill: parent
            visible: root.hasValue

            NumberAnimation {
                id: turn
                target: needle
                property: "rotation"
                duration: 500
                easing.type: Easing.OutQuad
            }

            Rectangle {
                anchors.bottom: parent.verticalCenter
                anchors.horizontalCenter: parent.horizontalCenter
                width: 4
                height: parent.height / 2 - 34
                color: root.needleColor
                radius: 2
            }
        }

        Rectangle {
            anchors.centerIn: parent
            width: 12
            height: 12
            radius: 6
            color: "#444444"
        }

        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 110
            spacing: 2

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.min(implicitWidth, 130)
                elide: Text.ElideRight
                text: root.label
                font.bold: true
                font.pixelSize: 13
                style: Text.Outline // readable with the needle behind it
                styleColor: "#f8f8f8"
            }
            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: root.reading.text || "\u2014"
                font.pixelSize: 17
                style: Text.Outline // readable with the needle behind it
                styleColor: "#f8f8f8"
                color: "#222222"
            }
        }
    }
}
