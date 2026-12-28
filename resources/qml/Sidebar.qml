// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The controllers' states, then the widgets chosen in the Dashboard editor (layout.sidebar)
Rectangle {
    id: sidebar
    readonly property color textColor: textOn(color)
    color: layout.sidebarColor || (app.darkTheme ? "#222222" : "#f0f0f0")

    // Changes only when widgets are added, removed or moved, so other edits update them in place
    property var widgetIds: []
    readonly property var widgets: layout ? layout.sidebar : []
    onWidgetsChanged: {
        let ids = widgets.map(w => w.id)
        if (JSON.stringify(ids) !== JSON.stringify(widgetIds)) widgetIds = ids
    }

    ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        ColumnLayout {
            x: 10
            width: scroll.availableWidth - 24 // room for the scroll bar
            spacing: 15

            Label {
                text: qsTr("Controllers")
                font.pixelSize: 18
                font.bold: true
                color: sidebar.textColor
                Layout.topMargin: 5
            }

            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: contentHeight
                model: controllerModel
                interactive: false
                clip: true

                delegate: ItemDelegate {
                    width: parent.width
                    background: Rectangle {
                        color: app.darkTheme ? "#333333" : "#e0e0e0"
                        visible: highlighted || hovered
                    }
                    contentItem: RowLayout {
                        spacing: 10
                        ColumnLayout {
                            Label {
                                text: name
                                font.bold: true
                                color: sidebar.textColor
                            }
                        }
                        Item {
                            Layout.fillWidth: true
                        }
                        Label {
                            // broker connected, but the device's status topic says offline
                            visible: status === 2 && deviceState === "Offline"
                            text: qsTr("Offline")
                            color: "red"
                        }
                        Rectangle {
                            width: 12
                            height: 12
                            radius: 6
                            // green: connected and the device isn't offline; red: error or device offline; orange: (re)connecting
                            color: status === 3 || (status === 2 && deviceState === "Offline") ? "red" : (status === 2 ? "green" : "orange")
                        }
                    }
                }
            }

            Repeater {
                model: sidebar.widgetIds

                WidgetLoader {
                    required property string modelData
                    widgetId: modelData
                    widgets: sidebar.widgets

                    // A widget just added may be out of sight
                    onSelectedChanged: if (selected) Qt.callLater(showWhole)
                    onYChanged: if (selected) Qt.callLater(showWhole) // moved up or down
                    function showWhole() {
                        let view = scroll.contentItem
                        view.contentY = Math.max(0, Math.min(y, Math.max(view.contentY, y + height + 20 - view.height)))
                    }

                    // A widget for a controller that isn't in use, or a gauge while they're
                    // turned off in the settings, is only shown while editing
                    readonly property bool gauge: widgetData.type === "Analog" || widgetData.type === "Level"
                    visible: editing || ((link === "" || controller !== null) && (!gauge || app.showGauges))

                    // a list of values takes the whole width unless given one
                    readonly property bool fills: widgetData.type === "Values" && !widgetData.width && !resized.width
                    Layout.fillWidth: fills
                    Layout.alignment: fills ? 0 : Qt.AlignHCenter
                    Layout.preferredWidth: wantedWidth
                    Layout.maximumWidth: parent.width
                    Layout.preferredHeight: wantedHeight
                }
            }

            Item { Layout.preferredHeight: 20 }
        }
    }
}
