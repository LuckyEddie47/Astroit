// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import ".."

WidgetFrame {
    id: widget
    implicitWidth: 110
    implicitHeight: 200

    LevelGauge {
        anchors.fill: parent
        anchors.margins: 8
        label: widget.label
        reading: widget.compactReading
        barColor: widget.accent || "#2196F3"
    }
}
