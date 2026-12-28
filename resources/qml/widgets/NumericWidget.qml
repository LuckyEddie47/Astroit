// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls

WidgetFrame {
    id: widget
    implicitWidth: 120
    implicitHeight: 80

    Label {
        id: caption
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 8
        text: widget.label
        font.pixelSize: Math.max(12, widget.height * 0.15)
        color: app.darkTheme ? "#aaa" : "#666"
        elide: Text.ElideRight
    }
    Label {
        anchors.top: caption.bottom
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 6
        text: widget.reading.text || "\u2014"
        fontSizeMode: Text.Fit // as large as fits: "+43\u00b0 59\u2032 06\u2033" is longer than "45.00\u00b0"
        minimumPixelSize: 10
        font.pixelSize: Math.max(24, widget.height * 0.45)
        font.bold: true
        color: widget.textColor
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
    }
}
