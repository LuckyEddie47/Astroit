// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick

// Base for the Dashboard's widgets, each of which sets its usual size as its implicit size
Rectangle {
    // The Dashboard's loader for this widget, set once loaded
    property var source: null

    readonly property string label: source ? source.widgetData.label : ""
    readonly property var reading: source ? source.reading : ({})               // full precision
    readonly property var compactReading: source ? source.compactReading : ({}) // for gauges
    readonly property bool focused: !!source && source.focused
    readonly property var settings: source ? source.widgetData : ({})
    readonly property string background: settings.background || ""
    readonly property string accent: settings.color || ""   // the user's colour, or ""
    readonly property color textColor: accent || textOn(color)
    readonly property color captionColor: Qt.alpha(textColor, 0.7)
    property bool showsStale: false // true if it shows old values in its own way

    radius: 4
    color: background || (app.darkTheme ? "#2d2d2d" : "white")
    border.color: focused ? focusColor : (app.darkTheme ? "#444" : "#ccc")
    border.width: focused ? 3 : (background === "transparent" ? 0 : 1)
}
