// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Text field for a setting. Always shows the current one, except while it's being typed in.
TextField {
    property string shown: ""
    signal edited(string text)
    Layout.fillWidth: true
    selectByMouse: true
    text: shown
    onShownChanged: text = shown
    onEditingFinished: {
        if (text !== shown) edited(text)
        text = shown // the old one again if it wasn't accepted
    }
}
