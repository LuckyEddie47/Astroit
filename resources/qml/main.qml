// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QtQuick3D
import QtQuick3D.Helpers

ApplicationWindow {
    id: mainWindow
    width: 1024
    height: 768
    visible: false // shown once its saved position and size are set
    title: qsTr("Astroit")

    // Position and size when not maximized: what to go back to, and what is saved.
    // Recorded once a move or resize settles, because the geometry can change to the
    // maximized one just before visibility does.
    property rect normalGeometry: Qt.rect(0, 0, 0, 0)
    function recordGeometry() {
        if (visibility === Window.Windowed) normalGeometry = Qt.rect(x, y, width, height)
    }
    Timer { id: geometrySettled; interval: 300; onTriggered: mainWindow.recordGeometry() }
    onXChanged: geometrySettled.restart()
    onYChanged: geometrySettled.restart()
    onWidthChanged: geometrySettled.restart()
    onHeightChanged: geometrySettled.restart()

    Component.onCompleted: {
        if (app.layoutProblem) layoutProblemDialog.show(qsTr("Layout not loaded"), app.layoutProblem)
        let saved = app.savedWindow()
        if (saved.width > 0) {
            x = saved.x
            y = saved.y
            width = saved.width
            height = saved.height
            normalGeometry = saved
        }
        if (app.savedWindowMaximized()) showMaximized()
        else show()
    }

    onClosing: {
        recordGeometry()
        app.saveWindow(normalGeometry, visibility === Window.Maximized)
    }

    // Controls (header, footer, labels, buttons, fields) take their colours from this palette,
    // so they match app.darkTheme rather than whatever palette the platform supplies
    function themed(dark, light) { return app.darkTheme ? dark : light }
    palette.window: themed("#222222", "#f0f0f0")
    palette.windowText: themed("#eeeeee", "#000000")
    palette.base: themed("#2d2d2d", "#ffffff")
    palette.alternateBase: themed("#333333", "#f5f5f5")
    palette.text: themed("#eeeeee", "#000000")
    palette.button: themed("#3a3a3a", "#e8e8e8")
    palette.buttonText: themed("#eeeeee", "#000000")
    palette.brightText: themed("#ffffff", "#ffffff")
    palette.light: themed("#4a4a4a", "#ffffff")
    palette.midlight: themed("#444444", "#e3e3e3")
    palette.mid: themed("#555555", "#b8b8b8")
    palette.dark: themed("#1a1a1a", "#9f9f9f")
    palette.shadow: themed("#000000", "#767676")
    palette.highlight: themed("#2a82da", "#308cc6")
    palette.highlightedText: "#ffffff"
    palette.placeholderText: themed("#888888", "#777777")
    palette.toolTipBase: themed("#333333", "#ffffdc")
    palette.toolTipText: themed("#eeeeee", "#000000")
    palette.disabled.windowText: themed("#777777", "#9a9a9a")
    palette.disabled.text: themed("#777777", "#9a9a9a")
    palette.disabled.buttonText: themed("#777777", "#9a9a9a")

    property var observatoryController: app.getController("Observatory")
    property var telescopeController: app.getController("Telescope")

    // Opacity for values that aren't being updated (see ControllerProxy::stale)
    readonly property real staleOpacity: 0.4

    // true once ctrl has a value for the named property (see ControllerProxy::values)
    function received(ctrl, name) {
        return !!ctrl && ctrl.values[name] !== undefined
    }

    // the formatted value, or a dash while nothing has been received for it
    function shown(ctrl, name, text) {
        return received(ctrl, name) ? text : "\u2014"
    }

    // e.g. "Offline · last update 11:42:07", for a controller whose values are stale
    function staleText(ctrl) {
        if (!ctrl || !ctrl.stale) return ""
        var why = ctrl.deviceState === "Offline" ? qsTr("Offline")
                : ctrl.status === "Connecting" ? qsTr("Connecting")
                : qsTr("Not connected")
        var when = (ctrl.lastUpdate && !isNaN(ctrl.lastUpdate.getTime()))
                ? qsTr("last update %1").arg(Qt.formatDateTime(ctrl.lastUpdate, "HH:mm:ss"))
                : qsTr("no data yet")
        return why + " · " + when
    }
    
    // Validation error banner
    Rectangle {
        id: validationBanner
        width: parent.width
        height: (layout && !layout.isValid) ? 40 : 0
        color: "#e74c3c"
        visible: height > 0
        z: 999
        anchors.top: parent.top
        
        Behavior on height { NumberAnimation { duration: 200 } }
        
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 20
            
            Label {
                text: "⚠ " + (layout ? layout.validationError : "")
                color: "white"
                font.bold: true
                Layout.fillWidth: true
                elide: Text.ElideRight
            }
            
            Button {
                text: "Reset to Defaults"
                flat: true
                palette.buttonText: "white"
                onClicked: resetLayoutDialog.open()
            }
        }
    }
    
    property var selectedSceneNode: null

    // Why an imported model can't be shown, by scene node id; set by ImportedModel
    property var modelErrors: ({})
    function setModelError(nodeId, error) {
        if ((modelErrors[nodeId] || "") === error) return
        let errors = Object.assign({}, modelErrors)
        errors[nodeId] = error
        modelErrors = errors
    }

    // Adds a part to the scene and selects it. Named box, box 2, box 3...
    function addPart(name, model, size) {
        let id = name
        for (let n = 2; layout.sceneNodes.some(node => node.id === id); n++) id = name + " " + n
        layout.addSceneNode({
            "id": id,
            "model": model,
            "size": size,
            "motion": { "type": "none", "axis": Qt.vector3d(0, 1, 0), "property": "" }
        })
        selectedSceneNode = layout.sceneNodes.find(node => node.id === id) || null
    }

    // Controller whose sidebar panel and scene parts are highlighted, by clicking either; "" for none
    property string focusedController: ""
    readonly property color focusColor: "#ffb300"

    // Clicking the same one again turns it off
    function toggleFocus(name) {
        if (!app.editorMode) focusedController = (focusedController === name) ? "" : name
    }

    // The controller that moves a scene node, or that moves what it's mounted on; "" if neither
    function controllerOfNode(nodeId) {
        let nodes = layout ? layout.sceneNodes : []
        for (let depth = 0; nodeId && depth <= nodes.length; depth++) {
            let node = nodes.find(n => n.id === nodeId)
            if (!node) return ""
            if (node.motion && node.motion.type && node.motion.type !== "none" && node.motion.property)
                return node.motion.property.split('.')[0]
            nodeId = node.parent
        }
        return ""
    }

    Connections {
        target: app
        function onEditorModeChanged() { focusedController = "" }
        function onLayoutNotSaved(reason) { layoutProblemDialog.show(qsTr("Layout not saved"), reason) }
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.margins: 5
            Label {
                text: qsTr("Astroit")
                font.bold: true
                font.pixelSize: 16
                Layout.leftMargin: 10
            }
            Item { Layout.fillWidth: true }
            ToolButton {
                text: app.showDashboard ? qsTr("3D View") : qsTr("Dashboard")
                onClicked: app.showDashboard = !app.showDashboard
            }
            ToolButton {
                visible: !app.showDashboard
                text: app.editorMode ? qsTr("Exit Editor") : qsTr("Edit Scene")
                onClicked: {
                    app.editorMode = !app.editorMode
                    if (!app.editorMode) {
                        selectedSceneNode = null
                        app.saveLayout()
                    }
                }
            }
            ToolButton {
                text: qsTr("Settings")
                onClicked: settingsDialog.open()
            }
        }
    }

    FileDialog {
        id: importDialog
        title: qsTr("Import 3D model")
        nameFilters: [qsTr("glTF models (*.glb *.gltf)")]
        onAccepted: {
            let result = app.importModel(selectedFile)
            if (result.error) {
                importErrorDialog.message = result.error
                importErrorDialog.open()
            } else {
                addPart(result.name, result.model, Qt.vector3d(0.5, 0.5, 0.5))
            }
        }
    }

    Dialog {
        id: layoutProblemDialog
        property string message: ""
        function show(heading, text) {
            title = heading
            message = text
            open()
        }
        anchors.centerIn: parent
        width: 460
        modal: true
        standardButtons: Dialog.Ok
        Label {
            width: parent.width
            wrapMode: Text.Wrap
            text: layoutProblemDialog.message
        }
    }

    Dialog {
        id: resetLayoutDialog
        title: qsTr("Reset the layout?")
        anchors.centerIn: parent
        width: 400
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("Your 3D scene and Dashboard will be replaced by the default ones and saved. "
                     + "Undo in the scene editor can bring the scene back until you close Astroit, but not the Dashboard.\n\n"
                     + "To keep your layout, choose Cancel and correct the problem in the editor.")
        }
        onAccepted: {
            selectedSceneNode = null
            app.resetLayout()
        }
    }

    Dialog {
        id: importErrorDialog
        property string message: ""
        title: qsTr("The model can't be imported")
        anchors.centerIn: parent
        width: 380
        modal: true
        standardButtons: Dialog.Ok
        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: importErrorDialog.message
        }
    }

    Dialog {
        id: replaceSceneDialog
        property var scene: ({ name: "", file: "" })
        title: qsTr("Replace the scene?")
        anchors.centerIn: parent
        width: 380
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel
        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("All the parts in the scene will be replaced by \"%1\". You can undo this until you close Astroit.").arg(replaceSceneDialog.scene.name)
        }
        onAccepted: {
            selectedSceneNode = null
            layout.loadScene(scene.file)
        }
    }

    Dialog {
        id: settingsDialog
        title: qsTr("Settings")
        x: (parent.width - width) / 2
        y: (parent.height - height) / 2
        width: 450
        height: 500
        modal: true
        standardButtons: Dialog.Ok | Dialog.Cancel

        ColumnLayout {
            anchors.fill: parent
            spacing: 0

            TabBar {
                id: settingsTabBar
                Layout.fillWidth: true
                TabButton { text: qsTr("GUI") }
                TabButton { text: qsTr("Network") }
                TabButton { text: qsTr("Controllers") }
            }

            StackLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: 15
                currentIndex: settingsTabBar.currentIndex

                // GUI Settings Page
                ScrollView {
                    ColumnLayout {
                        width: parent.width
                        spacing: 15

                        Label {
                            text: qsTr("Appearance")
                            font.bold: true
                        }

                        RowLayout {
                            Label { text: qsTr("Theme:") }
                            ComboBox {
                                id: themeCombo
                                model: ["Dark", "Light", "System"]
                                currentIndex: model.indexOf(app.theme)
                            }
                        }

                        Label {
                            text: qsTr("Visibility")
                            font.bold: true
                            Layout.topMargin: 10
                        }

                        CheckBox {
                            id: showGaugesCheck
                            text: qsTr("Show Visual Gauges")
                            checked: app.showGauges
                        }

                        CheckBox {
                            id: show3DViewCheck
                            text: qsTr("Show 3D Visualization")
                            checked: app.show3DView
                        }

                        RowLayout {
                            Label { text: qsTr("Sidebar Width:") }
                            Slider {
                                id: sidebarWidthSlider
                                from: 200
                                to: 500
                                value: app.sidebarWidth
                            }
                            Label { text: Math.round(sidebarWidthSlider.value) + "px" }
                        }

                        RowLayout {
                            Label { text: qsTr("Sidebar Position:") }
                            ComboBox {
                                id: sidebarPositionCombo
                                model: ["Left", "Right"]
                                currentIndex: model.indexOf(app.sidebarPosition)
                            }
                        }
                    }
                }

                // Network Settings Page
                ScrollView {
                    ColumnLayout {
                        width: parent.width
                        spacing: 15

                        Label {
                            text: qsTr("MQTT Broker")
                            font.bold: true
                        }

                        RowLayout {
                            Label { text: qsTr("Host:"); Layout.preferredWidth: 100 }
                            TextField {
                                id: mqttHostField
                                text: app.mqttHost
                                Layout.fillWidth: true
                            }
                        }

                        RowLayout {
                            Label { text: qsTr("Port:"); Layout.preferredWidth: 100 }
                            SpinBox {
                                id: mqttPortSpin
                                from: 1
                                to: 65535
                                value: app.mqttPort
                                editable: true
                            }
                        }

                        RowLayout {
                            Label { text: qsTr("Username:"); Layout.preferredWidth: 100 }
                            TextField {
                                id: mqttUsernameField
                                text: app.mqttUsername
                                Layout.fillWidth: true
                            }
                        }

                        RowLayout {
                            Label { text: qsTr("Password:"); Layout.preferredWidth: 100 }
                            TextField {
                                id: mqttPasswordField
                                text: app.mqttPassword
                                echoMode: TextInput.Password
                                Layout.fillWidth: true
                            }
                        }

                        Label {
                            text: qsTr("MQTT Timing")
                            font.bold: true
                            Layout.topMargin: 10
                        }

                        RowLayout {
                            Label { text: qsTr("Timeout (s):"); Layout.preferredWidth: 100 }
                            SpinBox {
                                id: mqttTimeoutSpin
                                from: 5    // 0.5 * 10
                                to: 300   // 30.0 * 10
                                value: Math.round(app.mqttTimeout * 10)
                                stepSize: 5
                                editable: true
                                
                                property real realValue: value / 10.0

                                textFromValue: function(value, locale) {
                                    return Number(value / 10.0).toLocaleString(locale, 'f', 1)
                                }

                                valueFromText: function(text, locale) {
                                    return Math.round(Number.fromLocaleString(locale, text) * 10)
                                }
                            }
                        }

                        RowLayout {
                            Label { text: qsTr("Reconnect (s):"); Layout.preferredWidth: 100 }
                            SpinBox {
                                id: reconnectIntervalSpin
                                from: 1
                                to: 300
                                value: app.reconnectInterval
                                editable: true
                            }
                        }
                        
                        Label {
                            text: qsTr("Note: Network changes may require application restart.")
                            font.italic: true
                            font.pixelSize: 11
                            color: "orange"
                            Layout.topMargin: 10
                        }
                    }
                }

                // Controllers Settings Page
                ScrollView {
                    ColumnLayout {
                        width: parent.width
                        spacing: 15

                        Label {
                            text: qsTr("Manage Controllers")
                            font.bold: true
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: contentHeight
                            model: controllerModel
                            interactive: false
                            clip: true

                            delegate: RowLayout {
                                width: ListView.view.width
                                spacing: 10
                                
                                CheckBox {
                                    text: name
                                    checked: isEnabled
                                    onToggled: isEnabled = checked
                                }
                                
                                Label {
                                    text: "(" + type + ")"
                                    font.italic: true
                                    color: "gray"
                                    Layout.fillWidth: true
                                }

                                Label {
                                    // broker connected, but the device's status topic says offline
                                    visible: status === 2 && deviceState === "Offline"
                                    text: qsTr("Offline")
                                    color: "red"
                                }

                                Rectangle {
                                    width: 10
                                    height: 10
                                    radius: 5
                                    // green: connected and the device isn't offline; red: error or device offline; orange: (re)connecting
                                    color: status === 3 || (status === 2 && deviceState === "Offline") ? "red" : (status === 2 ? "green" : "orange")
                                }
                            }
                        }

                        Label {
                            text: qsTr("Note: Disabling a controller stops all polling and disconnects from the broker.")
                            font.italic: true
                            font.pixelSize: 11
                            color: "gray"
                            Layout.topMargin: 10
                            wrapMode: Text.WordWrap
                            Layout.fillWidth: true
                        }
                    }
                }
            }
        }

        onAccepted: {
            // Save GUI settings
            app.theme = themeCombo.currentText
            app.showGauges = showGaugesCheck.checked
            app.show3DView = show3DViewCheck.checked
            app.sidebarWidth = Math.round(sidebarWidthSlider.value)
            app.sidebarPosition = sidebarPositionCombo.currentText

            // Save Network settings
            app.mqttHost = mqttHostField.text
            app.mqttPort = mqttPortSpin.value
            app.mqttUsername = mqttUsernameField.text
            app.mqttPassword = mqttPasswordField.text
            app.mqttTimeout = mqttTimeoutSpin.realValue
            app.reconnectInterval = reconnectIntervalSpin.value

            app.saveConfig()
        }
    }

    RowLayout {
        anchors.fill: parent
        // the scene editor sits beside the content, not over it
        anchors.rightMargin: sceneEditorPanel.visible ? sceneEditorPanel.width : 0
        spacing: 0
        layoutDirection: app.sidebarPosition === "Right" ? Qt.RightToLeft : Qt.LeftToRight

        // Sidebar
        Rectangle {
            Layout.fillHeight: true
            Layout.preferredWidth: app.sidebarWidth
            color: app.darkTheme ? "#222222" : "#f0f0f0"
            visible: true // Could add a toggle for this too

            ScrollView {
                anchors.fill: parent
                ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                clip: true

                ColumnLayout {
                    width: parent.width - 20
                    anchors.margins: 10
                    spacing: 15

                    Label {
                        text: qsTr("Controllers")
                        font.pixelSize: 18
                        font.bold: true
                        color: app.darkTheme ? "white" : "black"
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
                                        color: app.darkTheme ? "white" : "black"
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

                    // Data display
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: observatoryColumn.implicitHeight + 20
                        color: app.darkTheme ? "#333333" : "white"
                        radius: 5
                        readonly property bool focused: observatoryController !== null && focusedController === observatoryController.name
                        border.color: focused ? focusColor : "#cccccc"
                        border.width: focused ? 3 : 1
                        visible: observatoryController !== null
                        TapHandler { onTapped: toggleFocus(observatoryController.name) }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }

                        ColumnLayout {
                            id: observatoryColumn
                            anchors.fill: parent
                            anchors.margins: 10

                            Label {
                                text: observatoryController ? observatoryController.name : ""
                                font.bold: true
                                color: app.darkTheme ? "white" : "black"
                            }

                            Label {
                                visible: text !== ""
                                text: staleText(observatoryController)
                                color: "orange"
                                font.italic: true
                            }

                            GridLayout {
                                columns: 2
                                opacity: observatoryController && observatoryController.stale ? staleOpacity : 1.0
                                Label {
                                    text: "Azimuth:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                }
                                Label {
                                    text: shown(observatoryController, "Azimuth", observatoryController ? observatoryController.azimuth.toFixed(2) + "°" : "")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "Altitude:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                    visible: received(observatoryController, "Altitude")
                                }
                                Label {
                                    text: shown(observatoryController, "Altitude", observatoryController ? observatoryController.altitude.toFixed(2) + "°" : "")
                                    visible: received(observatoryController, "Altitude")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "RA:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                    visible: received(observatoryController, "RA")
                                }
                                Label {
                                    text: shown(observatoryController, "RA", observatoryController ? observatoryController.ra.toFixed(3) : "")
                                    visible: received(observatoryController, "RA")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "Dec:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                    visible: received(observatoryController, "Dec")
                                }
                                Label {
                                    text: shown(observatoryController, "Dec", observatoryController ? observatoryController.dec.toFixed(3) : "")
                                    visible: received(observatoryController, "Dec")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "Shutter:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                }
                                Label {
                                    text: shown(observatoryController, "Shutter", observatoryController ? observatoryController.shutterStatus : "")
                                    color: observatoryController && observatoryController.shutterStatus === "Error" ? "red" : (app.darkTheme ? "white" : "black")
                                    font.bold: true
                                }
                            }
                        }
                    }

                    ShutterStatus {
                        Layout.alignment: Qt.AlignHCenter
                        status: observatoryController ? observatoryController.shutterStatus : "Unknown"
                        position: observatoryController ? observatoryController.values.ShutterPosition : undefined
                        readonly property bool focused: observatoryController !== null && focusedController === observatoryController.name
                        border.color: focused ? focusColor : "#cccccc"
                        border.width: focused ? 3 : 1
                        TapHandler { onTapped: toggleFocus(observatoryController.name) }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }
                        visible: observatoryController !== null
                        opacity: observatoryController && observatoryController.stale ? staleOpacity : 1.0
                        color: app.darkTheme ? "#333333" : "white"
                    }

                    // Telescope Data display
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: telescopeColumn.implicitHeight + 20
                        color: app.darkTheme ? "#333333" : "white"
                        radius: 5
                        readonly property bool focused: telescopeController !== null && focusedController === telescopeController.name
                        border.color: focused ? focusColor : "#cccccc"
                        border.width: focused ? 3 : 1
                        visible: telescopeController !== null
                        TapHandler { onTapped: toggleFocus(telescopeController.name) }
                        HoverHandler { cursorShape: Qt.PointingHandCursor }

                        ColumnLayout {
                            id: telescopeColumn
                            anchors.fill: parent
                            anchors.margins: 10

                            Label {
                                text: telescopeController ? telescopeController.name : ""
                                font.bold: true
                                color: app.darkTheme ? "white" : "black"
                            }

                            Label {
                                visible: text !== ""
                                text: staleText(telescopeController)
                                color: "orange"
                                font.italic: true
                            }

                            GridLayout {
                                columns: 2
                                opacity: telescopeController && telescopeController.stale ? staleOpacity : 1.0
                                Label {
                                    text: "Azimuth:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                }
                                Label {
                                    text: shown(telescopeController, "Azimuth", telescopeController ? telescopeController.azimuth.toFixed(2) + "°" : "")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "Altitude:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                }
                                Label {
                                    text: shown(telescopeController, "Altitude", telescopeController ? telescopeController.altitude.toFixed(2) + "°" : "")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "RA:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                }
                                Label {
                                    text: shown(telescopeController, "RA", telescopeController ? telescopeController.ra.toFixed(3) : "")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "Dec:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                }
                                Label {
                                    text: shown(telescopeController, "Dec", telescopeController ? telescopeController.dec.toFixed(3) : "")
                                    color: app.darkTheme ? "white" : "black"
                                }

                                Label {
                                    text: "Side of Pier:"
                                    color: app.darkTheme ? "#bbbbbb" : "#666666"
                                }
                                Label {
                                    text: shown(telescopeController, "PierSide", telescopeController ? telescopeController.sideOfPier : "")
                                    color: app.darkTheme ? "white" : "black"
                                }
                            }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        visible: app.showGauges
                        spacing: 15

                        Label {
                            text: qsTr("Visual Gauges")
                            font.pixelSize: 18
                            font.bold: true
                            Layout.topMargin: 10
                            color: app.darkTheme ? "white" : "black"
                        }

                        CircularGauge {
                            Layout.alignment: Qt.AlignHCenter
                            label: "Dome Azimuth"
                            value: observatoryController ? observatoryController.azimuth : 0
                            opacity: observatoryController && observatoryController.stale ? staleOpacity : 1.0
                            width: 180
                            height: 180
                        }

                        CircularGauge {
                            Layout.alignment: Qt.AlignHCenter
                            label: "Mount Azimuth"
                            value: telescopeController ? telescopeController.azimuth : 0
                            opacity: telescopeController && telescopeController.stale ? staleOpacity : 1.0
                            width: 180
                            height: 180
                            needleColor: "blue"
                        }

                        LevelGauge {
                            Layout.alignment: Qt.AlignHCenter
                            label: "Altitude"
                            value: telescopeController ? telescopeController.altitude : 0
                            opacity: telescopeController && telescopeController.stale ? staleOpacity : 1.0
                            width: 80
                            height: 180
                        }
                    }

                    Item {
                        Layout.preferredHeight: 20
                    }
                }
            }
        }

        // Main Content Area
        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: app.showDashboard ? 1 : 0

            // 3D View
            View3D {
                id: view3D
                visible: app.show3DView && !app.showDashboard

            environment: SceneEnvironment {
                clearColor: app.darkTheme ? "#111111" : "#eeeeee"
                backgroundMode: SceneEnvironment.Color
            }

            // Controllers that move something in the scene (from the nodes' motion links)
            readonly property var sceneControllers: {
                let names = []
                let nodes = layout ? layout.sceneNodes : []
                for (let i = 0; i < nodes.length; i++) {
                    let link = nodes[i].motion ? nodes[i].motion.property : ""
                    if (!link) continue
                    let name = link.split('.')[0]
                    if (name && names.indexOf(name) < 0) names.push(name)
                }
                return names
            }

            // Id of the scene node drawn at a point, or "". While an enclosure such as the dome is
            // see-through, what's inside it comes before the enclosure itself.
            function nodeAt(x, y) {
                let enclosureId = ""
                for (let hit of pickAll(x, y)) {  // nearest first
                    let id = hit.objectHit ? hit.objectHit.objectName : ""
                    if (!id) continue
                    // set on the model itself, or for an imported one on what holds it
                    let object = hit.objectHit
                    while (object && object.clickThrough === undefined) object = object.parent
                    if (!object || !object.clickThrough) return id
                    if (!enclosureId) enclosureId = id
                }
                return enclosureId
            }

            // One line per scene controller whose data is stale; its parts of the scene are faded
            // (bottom left: the top can be covered by the window's validation banner)
            Column {
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.margins: 10
                spacing: 4
                z: 1

                Repeater {
                    model: view3D.sceneControllers
                    delegate: Rectangle {
                        required property string modelData
                        property var ctrl: app.getController(modelData)
                        visible: ctrl !== null && ctrl.stale
                        width: staleLabel.implicitWidth + 16
                        height: staleLabel.implicitHeight + 8
                        radius: 4
                        color: "#cc000000"
                        border.color: "orange"

                        Label {
                            id: staleLabel
                            anchors.centerIn: parent
                            text: qsTr("%1: %2. Faded parts show the last known position.")
                                    .arg(modelData).arg(staleText(parent.ctrl))
                            color: "orange"
                        }
                    }
                }
            }

            // Fallback indicator if 3D scene has issues
            Text {
                anchors.centerIn: parent
                text: "3D Visualization Active"
                color: "white"
                visible: false // Only for debugging if needed
            }

            Node {
                id: sceneRoot

                DirectionalLight {
                    eulerRotation.x: -30
                    eulerRotation.y: -30
                    // so the sides facing away from the light aren't plain black
                    ambientColor: Qt.rgba(0.3, 0.3, 0.3, 1.0)
                }

                // Simple Ground Plane: 10 thick, its top at the foot of the dome and pier (-40)
                Model {
                    position: Qt.vector3d(0, -45, 0)
                    scale: Qt.vector3d(10, 0.1, 10)
                    source: "#Cube"
                    materials: [
                        DefaultMaterial {
                            diffuseColor: "gray"
                        }
                    ]
                }

                // Placeholder for the observatory/telescope
                Node {
                    id: observatoryNode
                    scale: Qt.vector3d(100, 100, 100)

                    SceneComposer {
                        sceneNodes: layout ? layout.sceneNodes : []
                    }
                }
            }

            Node {
                id: cameraPivot
                position: Qt.vector3d(0, 0, 0)

                Node {
                    id: cameraOrbit
                    eulerRotation.x: -25

                    PerspectiveCamera {
                        id: camera
                        position: Qt.vector3d(0, 0, 600)
                    }
                }
            }

            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                property real lastX: 0
                property real lastY: 0
                property real pressX: 0
                property real pressY: 0
                property bool moved: false

                onPressed: (mouse) => {
                    lastX = mouse.x
                    lastY = mouse.y
                    pressX = mouse.x
                    pressY = mouse.y
                    moved = false
                }

                onClicked: (mouse) => {
                    if (moved || mouse.button !== Qt.LeftButton) return
                    let nodeId = view3D.nodeAt(mouse.x, mouse.y)
                    if (app.editorMode) {
                        selectedSceneNode = layout.sceneNodes.find(node => node.id === nodeId) || null
                    } else {
                        let name = controllerOfNode(nodeId)
                        if (name) toggleFocus(name)
                        else focusedController = ""
                    }
                }

                onPositionChanged: (mouse) => {
                    let dx = mouse.x - lastX
                    let dy = mouse.y - lastY
                    
                    // from where it was pressed, so a slow drag isn't taken for a click
                    if (Math.abs(mouse.x - pressX) > 5 || Math.abs(mouse.y - pressY) > 5) moved = true
                    
                    if (mouse.buttons & Qt.LeftButton) {
                        if (app.editorMode && selectedSceneNode) {
                            // Object dragging logic
                            // Move object in the plane parallel to the camera
                            // Divide by 100.0 to account for observatoryNode scale
                            let moveScale = (camera.z / 1000.0) / 100.0
                            let move = Qt.vector3d(dx * moveScale, -dy * moveScale, 0)
                            let rotatedMove = cameraOrbit.mapDirectionToScene(move)
                            
                            let currentOffset = selectedSceneNode.offset
                            let newOffset = Qt.vector3d(currentOffset.x + rotatedMove.x,
                                                       currentOffset.y + rotatedMove.y,
                                                       currentOffset.z + rotatedMove.z)
                            
                            layout.updateSceneNode(selectedSceneNode.id, { "offset": newOffset })
                            
                            // Update our local copy so the next frame's dx/dy is applied to the new position
                            selectedSceneNode.offset = newOffset 
                        } else {
                            // Pan: move the pivot point in the plane of the camera
                            let panSpeed = camera.z / 1000.0
                            let move = Qt.vector3d(-dx * panSpeed, dy * panSpeed, 0)
                            cameraPivot.position = cameraPivot.position.plus(cameraOrbit.mapDirectionToScene(move))
                        }
                    } else if (mouse.buttons & Qt.RightButton) {
                        // Rotate: orbit around the pivot
                        cameraOrbit.eulerRotation.y -= dx * 0.2
                        cameraOrbit.eulerRotation.x = Math.max(-90, Math.min(20, cameraOrbit.eulerRotation.x - dy * 0.2))
                    }
                    
                    lastX = mouse.x
                    lastY = mouse.y
                }
            }

            WheelHandler {
                onWheel: (event) => {
                    let zoomSpeed = camera.z * 0.1
                    let newZ = camera.z - (event.angleDelta.y / 120.0) * zoomSpeed
                    camera.z = Math.max(100, Math.min(4000, newZ))
                }
            }
        }

        Dashboard {
                id: customDashboard
                visible: app.showDashboard
            }
        }
    }

    Rectangle {
        id: sceneEditorPanel
        // always leave some of the scene visible, even if the window is now smaller
        readonly property real maxWidth: Math.max(200, parent.width - app.sidebarWidth - 200)
        width: Math.min(app.sceneEditorWidth, maxWidth)
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        visible: app.editorMode && !app.showDashboard
        color: app.darkTheme ? "#222222" : "#f0f0f0"
        border.color: "#444"
        z: 10 // Ensure it's above the 3D view

        // Drag the left edge to resize; the width is saved when the drag ends
        MouseArea {
            id: sceneEditorResizer
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 8
            z: 1
            hoverEnabled: true
            cursorShape: Qt.SplitHCursor
            property real grabOffset: 0
            property int startWidth: 0

            onPressed: (mouse) => {
                grabOffset = mouse.x
                startWidth = app.sceneEditorWidth
            }
            onPositionChanged: (mouse) => {
                if (!pressed) return
                let area = sceneEditorPanel.parent
                let left = mapToItem(area, mouse.x, 0).x - grabOffset
                app.sceneEditorWidth = Math.round(Math.min(area.width - left, sceneEditorPanel.maxWidth))
            }
            onReleased: if (app.sceneEditorWidth !== startWidth) app.saveConfig()

            Rectangle {
                anchors.left: parent.left
                width: 3
                height: parent.height
                color: palette.highlight
                visible: sceneEditorResizer.containsMouse || sceneEditorResizer.pressed
            }
        }
        
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 10
            
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: qsTr("Scene Editor")
                    font.bold: true
                    font.pixelSize: 18
                    Layout.fillWidth: true
                }
                Button {
                    text: qsTr("Exit")
                    onClicked: {
                        app.editorMode = false
                        selectedSceneNode = null
                        app.saveLayout()
                    }
                }
            }
            
            RowLayout {
                Layout.fillWidth: true
                Button {
                    text: qsTr("Ready-made observatories...")
                    Layout.fillWidth: true
                    onClicked: readyMadeMenu.open()

                    Menu {
                        id: readyMadeMenu
                        y: parent.height
                        width: parent.width
                        Repeater {
                            model: layout.readyMadeScenes()
                            MenuItem {
                                required property var modelData
                                text: modelData.name
                                ToolTip.text: modelData.description
                                ToolTip.visible: hovered && modelData.description !== ""
                                ToolTip.delay: 500
                                onTriggered: {
                                    replaceSceneDialog.scene = modelData
                                    replaceSceneDialog.open()
                                }
                            }
                        }
                    }
                }
                Button {
                    text: qsTr("Undo")
                    visible: layout.canUndoScene
                    ToolTip.text: qsTr("Go back to the scene that was replaced")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                    onClicked: {
                        selectedSceneNode = null
                        layout.undoLoadScene()
                    }
                }
            }

            Label { text: qsTr("Scene Nodes") }
            ListView {
                Layout.fillWidth: true
                Layout.preferredHeight: 150
                model: layout ? layout.sceneNodes : []
                clip: true
                // keeps the selected part in view, also when an edit reloads the list
                currentIndex: selectedSceneNode ? layout.sceneNodes.findIndex(node => node.id === selectedSceneNode.id) : -1
                highlightMoveDuration: 0
                delegate: ItemDelegate {
                    width: parent.width
                    text: modelData.id + " (" + modelData.model + ")"
                    highlighted: selectedSceneNode && selectedSceneNode.id === modelData.id
                    onClicked: selectedSceneNode = modelData
                }
            }

            Label { text: qsTr("Add Part") }
            RowLayout {
                Layout.fillWidth: true
                ComboBox {
                    id: assetCombo
                    Layout.fillWidth: true
                    textRole: "name"
                    model: [
                        { name: qsTr("Box"), base: "box", model: "Box.qml", size: Qt.vector3d(0.4, 0.4, 0.4) },
                        { name: qsTr("Flat panel"), base: "panel", model: "Box.qml", size: Qt.vector3d(0.6, 0.03, 0.6) },
                        { name: qsTr("Four walls (open top)"), base: "walls", model: "Walls.qml", size: Qt.vector3d(1, 0.5, 1) },
                        { name: qsTr("Triangular block"), base: "triangle", model: "Prism.qml", size: Qt.vector3d(1, 0.5, 1) },
                        { name: qsTr("Triangular block, square corner"), base: "triangle", model: "CornerPrism.qml", size: Qt.vector3d(1, 0.5, 1) },
                        { name: qsTr("Cylinder"), base: "cylinder", model: "Cylinder.qml", size: Qt.vector3d(0.2, 0.4, 0.2) },
                        { name: qsTr("Sphere"), base: "sphere", model: "Sphere.qml", size: Qt.vector3d(0.3, 0.3, 0.3) },
                        { name: qsTr("Dome with shutter"), base: "dome", model: "Dome.qml" },
                        { name: qsTr("Pier"), base: "pier", model: "Pier.qml" },
                        { name: qsTr("Mount"), base: "mount", model: "MountAzimuth.qml" },
                        { name: qsTr("Telescope tube"), base: "tube", model: "Tube.qml" }
                    ]
                }
                Button {
                    text: "+"
                    onClicked: {
                        let part = assetCombo.model[assetCombo.currentIndex]
                        addPart(part.base, part.model, part.size || Qt.vector3d(1, 1, 1))
                    }
                }
            }
            Button {
                text: qsTr("Import 3D model (.glb, .gltf)...")
                Layout.fillWidth: true
                onClicked: importDialog.open()
            }
            
            SceneInspector {
                Layout.fillWidth: true
                Layout.fillHeight: true
                selectedNode: selectedSceneNode
                onRemoved: selectedSceneNode = null
                onRenamed: (id) => { selectedSceneNode = layout.sceneNodes.find(node => node.id === id) || null }
            }
        }
    }

    footer: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.margins: 5
            Label {
                text: qsTr("System Status: ") + app.systemStatus
                font.bold: true
            }
            Item {
                Layout.fillWidth: true
            }
            Label {
                text: Qt.formatDateTime(new Date(), "yyyy-MM-dd HH:mm:ss")
                Timer {
                    interval: 1000
                    running: true
                    repeat: true
                    onTriggered: parent.text = Qt.formatDateTime(new Date(), "yyyy-MM-dd HH:mm:ss")
                }
            }
        }
    }
}
