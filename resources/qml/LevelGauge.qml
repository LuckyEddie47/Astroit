// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import "gauge.js" as Gauge

// Upright bar for a number, drawn from zero if the scale goes below it
Rectangle {
    id: root
    property var reading: ({}) // see CapabilityRegistry::reading; use a compact one
    property string label: ""
    property color barColor: "#2196F3"
    property bool focused: false // highlighted along with its controller's scene parts

    implicitWidth: 90
    implicitHeight: 180
    color: "#f8f8f8"
    border.color: focused ? focusColor : "#cccccc"
    border.width: focused ? 3 : 1
    radius: 4

    readonly property real minValue: reading.min !== undefined ? reading.min : 0
    readonly property real maxValue: reading.max > minValue ? reading.max : minValue + 1
    readonly property real step: Gauge.step(maxValue - minValue, Math.max(2, Math.min(8, Math.floor(track.height / 18))))
    readonly property bool hasValue: typeof reading.value === "number"

    // distance from the top of the track
    function position(value) {
        let part = (value - minValue) / (maxValue - minValue)
        return track.height * (1 - Math.max(0, Math.min(1, part)))
    }

    Item {
        id: track
        anchors.fill: parent
        anchors.topMargin: 12
        anchors.bottomMargin: 48

        Repeater {
            model: Math.floor((root.maxValue - root.minValue) / root.step + 0.001) + 1
            delegate: Item {
                readonly property real mark: root.minValue + index * root.step
                y: root.position(mark)
                Rectangle {
                    x: 32
                    width: root.width - 42
                    height: 1
                    color: Math.abs(parent.mark) < 1e-9 ? "#666666" : "#d5d5d5"
                }
                Text {
                    width: 28
                    horizontalAlignment: Text.AlignRight
                    anchors.verticalCenter: parent.verticalCenter
                    text: Gauge.label(parent.mark)
                    font.pixelSize: 10
                    color: "#666666"
                }
            }
        }

        Rectangle {
            id: bar
            // both ends move together
            property real level: root.hasValue ? root.position(root.reading.value) : base
            readonly property real base: root.position(Math.max(root.minValue, Math.min(root.maxValue, 0)))
            Behavior on level { NumberAnimation { duration: 500; easing.type: Easing.OutQuad } }
            visible: root.hasValue
            x: 40
            width: root.width - 58
            y: Math.min(level, base)
            height: Math.max(2, Math.abs(level - base))
            color: root.barColor
        }
    }

    Column {
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 6
        anchors.horizontalCenter: parent.horizontalCenter

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.min(implicitWidth, root.width - 8)
            elide: Text.ElideRight
            text: root.label
            font.bold: true
            font.pixelSize: 11
        }
        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: root.reading.text || "\u2014"
            font.pixelSize: 14
            color: "#222222"
        }
    }
}
