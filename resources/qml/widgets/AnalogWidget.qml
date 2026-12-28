// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import ".."

WidgetFrame {
    id: widget
    implicitWidth: 200
    implicitHeight: 200

    CircularGauge {
        anchors.fill: parent
        anchors.margins: 8
        label: widget.label
        reading: widget.compactReading
        needleColor: widget.accent || "red"
    }
}
