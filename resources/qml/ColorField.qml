// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// A colour setting, typed or picked. Emptying it goes back to the usual colour.
RowLayout {
    id: field
    property alias shown: nameField.shown
    property alias placeholderText: nameField.placeholderText
    signal edited(string color)

    SettingField {
        id: nameField
        placeholderText: qsTr("Usual")
        ToolTip.text: qsTr("#RRGGBB or a name; empty for the usual colour")
        ToolTip.visible: hovered
        ToolTip.delay: 500
        onEdited: (text) => field.edited(text.trim())
    }
    Rectangle {
        implicitWidth: 24
        implicitHeight: 24
        radius: 3
        color: field.shown || "transparent"
        border.color: "gray"
        TapHandler { onTapped: { dialog.selectedColor = field.shown || "white"; dialog.open() } }
        HoverHandler { cursorShape: Qt.PointingHandCursor }
    }
    ColorDialog {
        id: dialog
        onAccepted: field.edited(String(selectedColor))
    }
}
