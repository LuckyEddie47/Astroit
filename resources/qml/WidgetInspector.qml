// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

// Settings of the widget selected in the Dashboard editor, on the Dashboard or in the
// sidebar; with none selected, those of the Dashboard and the sidebar themselves
Rectangle {
    id: inspector
    property string imageError: ""

    readonly property int sidebarIndex: layout.sidebar.findIndex(w => w.id === selectedWidgetId)
    readonly property var widget: sidebarIndex >= 0 ? layout.sidebar[sidebarIndex]
                                                    : layout.widgets.find(w => w.id === selectedWidgetId) || null
    readonly property bool isList: !!widget && widget.type === "Values"
    readonly property bool isGauge: !!widget && (widget.type === "Analog" || widget.type === "Level")

    function update(config) {
        if (widget) layout.updateWidget(widget.id, config)
    }

    width: 250
    color: app.darkTheme ? "#2d2d2d" : "white"
    border.color: "#444"

    FileDialog {
        id: imageDialog
        title: qsTr("Background image")
        nameFilters: [qsTr("Images (*.png *.jpg *.jpeg *.webp *.svg *.bmp)")]
        onAccepted: {
            let result = app.importBackground(selectedFile)
            importError.text = result.error ? qsTr("The image can't be used: %1").arg(result.error) : ""
            if (!result.error) layout.backgroundSource = result.source
        }
    }

    Dialog {
        id: resetSidebarDialog
        title: qsTr("Restore the usual sidebar?")
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: 360
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("Your own sidebar widgets will be replaced. The Dashboard and the 3D scene stay as they are.")
        }
        onAccepted: layout.resetSidebar()
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 15
        spacing: 15

        Label {
            text: !inspector.widget ? qsTr("Dashboard Settings")
                : inspector.sidebarIndex >= 0 ? qsTr("Sidebar Widget") : qsTr("Widget Properties")
            font.bold: true
            font.pixelSize: 16
        }

        ScrollView {
            id: settingsScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth

            ColumnLayout {
                width: settingsScroll.availableWidth - 14 // room for the scroll bar
                spacing: 10

                ColumnLayout {
                    visible: !inspector.widget
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1 // the panel's width, not that of the longest text
                    spacing: 10

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: qsTr("Click a widget, on the Dashboard or in the sidebar, to change it.")
                        font.italic: true
                    }

                    Label { text: qsTr("Background colour:") }
                    ColorField {
                        shown: layout.backgroundColor === "transparent" ? "" : layout.backgroundColor
                        onEdited: (color) => layout.backgroundColor = color
                    }

                    Label { text: qsTr("Background image:") }
                    Label {
                        Layout.fillWidth: true
                        visible: text !== ""
                        text: layout.backgroundSource.split("/").pop()
                        elide: Text.ElideMiddle
                        color: "gray"
                    }
                    Label {
                        id: importError
                        Layout.fillWidth: true
                        visible: text !== ""
                        wrapMode: Text.Wrap
                        color: "#F44336"
                    }
                    Label {
                        Layout.fillWidth: true
                        visible: text !== ""
                        text: inspector.imageError
                        wrapMode: Text.Wrap
                        color: "#F44336"
                    }
                    RowLayout {
                        Button {
                            text: qsTr("Choose...")
                            Layout.fillWidth: true
                            onClicked: imageDialog.open()
                        }
                        Button {
                            text: qsTr("Remove")
                            Layout.fillWidth: true
                            visible: layout.backgroundSource !== ""
                            onClicked: layout.backgroundSource = ""
                        }
                    }
                    ComboBox {
                        Layout.fillWidth: true
                        visible: layout.backgroundSource !== ""
                        textRole: "text"
                        valueRole: "value"
                        model: [
                            { value: "fill", text: qsTr("Fill, cropping the edges") },
                            { value: "fit", text: qsTr("Fit all of it") },
                            { value: "stretch", text: qsTr("Stretch") },
                            { value: "tile", text: qsTr("Repeat") },
                            { value: "center", text: qsTr("Actual size, centred") }
                        ]
                        readonly property int current: model.findIndex(entry => entry.value === layout.backgroundFill)
                        currentIndex: current
                        onCurrentChanged: currentIndex = current
                        onActivated: layout.backgroundFill = currentValue
                    }

                    CheckBox {
                        text: qsTr("Line up with the grid")
                        checked: layout.snapToGrid
                        onToggled: layout.snapToGrid = checked
                    }

                    Label { text: qsTr("Sidebar colour:"); Layout.topMargin: 10 }
                    ColorField {
                        shown: layout.sidebarColor
                        onEdited: (color) => layout.sidebarColor = color
                    }
                    Button {
                        text: qsTr("Restore the usual sidebar")
                        Layout.fillWidth: true
                        onClicked: resetSidebarDialog.open()
                    }
                }

                ColumnLayout {
                    visible: !!inspector.widget
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    spacing: 10

                    RowLayout {
                        visible: inspector.sidebarIndex >= 0
                        Button {
                            text: qsTr("Move up")
                            Layout.fillWidth: true
                            enabled: inspector.sidebarIndex > 0
                            onClicked: layout.moveSidebarWidget(selectedWidgetId, -1)
                        }
                        Button {
                            text: qsTr("Move down")
                            Layout.fillWidth: true
                            enabled: inspector.sidebarIndex < layout.sidebar.length - 1
                            onClicked: layout.moveSidebarWidget(selectedWidgetId, 1)
                        }
                    }

                    Label { text: qsTr("Label:") }
                    SettingField {
                        shown: inspector.widget ? inspector.widget.label : ""
                        onEdited: (text) => inspector.update({ "label": text })
                    }

                    Label { text: qsTr("Property:"); visible: !inspector.isList }
                    ComboBox {
                        visible: !inspector.isList
                        Layout.fillWidth: true
                        model: caps ? caps.allPropertyLinks : []
                        readonly property int current: model.indexOf(inspector.widget ? inspector.widget.property : "")
                        currentIndex: current
                        onCurrentChanged: currentIndex = current
                        onActivated: inspector.update({ "property": currentText })
                    }

                    Label { text: qsTr("Values, in the order they're ticked:"); visible: inspector.isList }
                    Column {
                        visible: inspector.isList
                        Layout.fillWidth: true
                        Repeater {
                            model: caps ? caps.allPropertyLinks : []
                            CheckBox {
                                required property string modelData
                                readonly property bool listed: !!inspector.widget && inspector.widget.properties.indexOf(modelData) >= 0
                                text: modelData
                                padding: 2
                                checked: listed
                                onListedChanged: checked = listed
                                onToggled: {
                                    let others = inspector.widget.properties.filter(link => link !== modelData)
                                    inspector.update({ "properties": checked ? others.concat(modelData) : others })
                                }
                            }
                        }
                    }

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: qsTr("Background colour (\"transparent\" for none):")
                    }
                    ColorField {
                        shown: inspector.widget ? inspector.widget.background : ""
                        onEdited: (color) => inspector.update({ "background": color })
                    }
                    Label { text: inspector.isGauge ? qsTr("Needle or bar colour:") : qsTr("Text colour:") }
                    ColorField {
                        shown: inspector.widget ? inspector.widget.color : ""
                        onEdited: (color) => inspector.update({ "color": color })
                    }

                    Label { text: qsTr("Size (or drag the corner):") }
                    RowLayout {
                        SettingField {
                            placeholderText: qsTr("Width")
                            shown: inspector.widget && inspector.widget.width ? String(inspector.widget.width) : ""
                            onEdited: (text) => inspector.update({ "width": parseFloat(text) || 0 })
                        }
                        SettingField {
                            placeholderText: qsTr("Height")
                            shown: inspector.widget && inspector.widget.height ? String(inspector.widget.height) : ""
                            onEdited: (text) => inspector.update({ "height": parseFloat(text) || 0 })
                        }
                    }

                    Label {
                        text: qsTr("Gauge scale, from and to:")
                        visible: scaleRow.visible
                    }
                    RowLayout {
                        id: scaleRow
                        visible: inspector.isGauge
                        SettingField {
                            placeholderText: qsTr("Automatic")
                            shown: inspector.widget && inspector.widget.min !== undefined ? String(inspector.widget.min) : ""
                            onEdited: (text) => inspector.update({ "min": text.trim() === "" ? null : text })
                        }
                        SettingField {
                            placeholderText: qsTr("Automatic")
                            shown: inspector.widget && inspector.widget.max !== undefined ? String(inspector.widget.max) : ""
                            onEdited: (text) => inspector.update({ "max": text.trim() === "" ? null : text })
                        }
                    }

                    Label { text: qsTr("Convert the value:"); visible: conversionCombo.visible }
                    ComboBox {
                        id: conversionCombo
                        readonly property bool on: visible && current === 1
                        visible: inspector.isGauge || (!!inspector.widget && inspector.widget.type === "Numeric")
                        Layout.fillWidth: true
                        model: [qsTr("No"), qsTr("From one range to another")]
                        readonly property int current: inspector.widget && inspector.widget.mapping.type === "linear" ? 1 : 0
                        currentIndex: current
                        onCurrentChanged: currentIndex = current
                        onActivated: inspector.update({ "mapping": { "type": currentIndex === 1 ? "linear" : "none" } })
                    }
                    Label { text: qsTr("From (lowest, highest):"); visible: conversionCombo.on }
                    RowLayout {
                        visible: conversionCombo.on
                        SettingField {
                            placeholderText: qsTr("Lowest")
                            shown: inspector.widget ? String(inspector.widget.mapping.in_min) : ""
                            onEdited: (text) => { if (!isNaN(parseFloat(text))) inspector.update({ "mapping": { "in_min": parseFloat(text) } }) }
                        }
                        SettingField {
                            placeholderText: qsTr("Highest")
                            shown: inspector.widget ? String(inspector.widget.mapping.in_max) : ""
                            onEdited: (text) => { if (!isNaN(parseFloat(text))) inspector.update({ "mapping": { "in_max": parseFloat(text) } }) }
                        }
                    }
                    Label { text: qsTr("To (lowest, highest):"); visible: conversionCombo.on }
                    RowLayout {
                        visible: conversionCombo.on
                        SettingField {
                            placeholderText: qsTr("Lowest")
                            shown: inspector.widget ? String(inspector.widget.mapping.out_min) : ""
                            onEdited: (text) => { if (!isNaN(parseFloat(text))) inspector.update({ "mapping": { "out_min": parseFloat(text) } }) }
                        }
                        SettingField {
                            placeholderText: qsTr("Highest")
                            shown: inspector.widget ? String(inspector.widget.mapping.out_max) : ""
                            onEdited: (text) => { if (!isNaN(parseFloat(text))) inspector.update({ "mapping": { "out_max": parseFloat(text) } }) }
                        }
                    }

                    Button {
                        text: qsTr("Delete Widget")
                        Layout.fillWidth: true
                        palette.button: "red"
                        onClicked: {
                            let id = selectedWidgetId
                            selectedWidgetId = ""
                            layout.removeWidget(id)
                        }
                    }
                }
            }
        }
    }
}
