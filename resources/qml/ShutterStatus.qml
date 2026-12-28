// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

Rectangle {
    id: root
    property string status: "Unknown"
    property var position: undefined // percent open, shown while moving or stopped part way

    width: 195
    height: 60
    color: "white"
    radius: 5
    border.color: "#cccccc"

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 10

        // Visual indicator
        Rectangle {
            width: 40
            height: 40
            radius: 5
            color: {
                if (root.status === "Open")
                    return "#4CAF50";    // Green
                if (root.status === "Closed" || root.status === "Error")
                    return "#F44336";  // Red
                if (root.status === "Opening" || root.status === "Closing")
                    return "#FFC107"; // Amber
                return "#9E9E9E"; // Gray
            }

            // Simple shutter icon
            Rectangle {
                anchors.centerIn: parent
                width: 30
                height: 4
                color: "white"
                rotation: root.status === "Open" ? 90 : 0
                Behavior on rotation {
                    NumberAnimation {
                        duration: 1000
                    }
                }
            }
        }

        ColumnLayout {
            Label {
                text: "Shutter Status"
                font.bold: true
                font.pixelSize: 12
            }
            Label {
                text: root.position !== undefined && ["Opening", "Closing", "Stopped"].indexOf(root.status) >= 0
                        ? qsTr("%1 · %2% open").arg(root.status).arg(Math.round(root.position)) : root.status
                font.pixelSize: root.status === "Open" || root.status === "Closed" ? 16 : 12
            }
        }
    }
}
