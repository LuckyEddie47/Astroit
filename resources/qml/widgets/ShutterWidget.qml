// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import ".."

WidgetFrame {
    id: widget
    implicitWidth: 210
    implicitHeight: 70

    ShutterStatus {
        anchors.fill: parent
        anchors.margins: 3
        color: "transparent"
        border.width: 0
        label: widget.label
        textColor: widget.textColor
        status: widget.source && widget.source.rawValue !== undefined ? String(widget.source.rawValue) : "Unknown"
        position: widget.source && widget.source.controller ? widget.source.controller.values.ShutterPosition : undefined
    }
}
