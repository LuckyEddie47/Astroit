// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: inspectorRoot
    width: 250
    color: app.darkTheme ? "#2d2d2d" : "white"
    border.color: "#444"
    
    property var selectedNode: null
    signal renamed(string id)
    signal removed()

    // Three number fields. Reports the whole vector when one is changed.
    component VectorField: RowLayout {
        id: field
        property vector3d value: Qt.vector3d(0, 0, 0)
        property string hint: ""
        signal edited(vector3d value)

        HoverHandler { id: fieldHover }
        ToolTip.text: hint
        ToolTip.visible: hint !== "" && fieldHover.hovered
        ToolTip.delay: 500

        Repeater {
            model: ["x", "y", "z"]
            TextField {
                required property string modelData
                Layout.fillWidth: true
                placeholderText: modelData.toUpperCase()
                selectByMouse: true
                function shownValue() { return String(Number(field.value[modelData].toFixed(3))) }
                text: shownValue()
                onEditingFinished: {
                    let number = parseFloat(text)
                    // unchanged, or not a number: put back what was there
                    if (isNaN(number) || text === shownValue()) {
                        text = Qt.binding(shownValue)
                        return
                    }
                    let changed = Qt.vector3d(field.value.x, field.value.y, field.value.z)
                    changed[modelData] = number
                    field.edited(changed)
                }
            }
        }
    }

    // Whether node is mounted on the part called id, directly or through others
    function isMountedOn(node, id) {
        for (let depth = 0; node && node.parent && depth <= layout.sceneNodes.length; depth++) {
            if (node.parent === id) return true
            let parent = node.parent
            node = layout.sceneNodes.find(n => n.id === parent)
        }
        return false
    }
    property var activeNode: {
        // Accessing sceneNodes forces re-evaluation when sceneNodesChanged is emitted
        let dummy = layout ? layout.sceneNodes : [] 
        if (!selectedNode || !layout) return null
        for (let i = 0; i < layout.sceneNodes.length; i++) {
            if (layout.sceneNodes[i].id === selectedNode.id) {
                return layout.sceneNodes[i]
            }
        }
        return null
    }
    
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 15
        spacing: 15
        
        Label {
            text: qsTr("Scene Node Properties")
            font.bold: true
            font.pixelSize: 16
        }
        
        ScrollView {
            id: propertiesScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: availableWidth // no horizontal scroll bar, which covered the last button
            
            ColumnLayout {
                width: propertiesScroll.availableWidth - 14 // room for the scroll bar
                spacing: 10
                enabled: activeNode !== null
                
                Label { text: qsTr("Name:") }
                TextField {
                    Layout.fillWidth: true
                    selectByMouse: true
                    function shownValue() { return activeNode ? activeNode.id : "" }
                    text: shownValue()
                    onEditingFinished: {
                        let name = text.trim()
                        if (activeNode && name !== activeNode.id && layout.renameSceneNode(activeNode.id, name))
                            inspectorRoot.renamed(name)
                        text = Qt.binding(shownValue) // the old name again if it was empty or taken
                    }
                }
                Label {
                    text: activeNode ? activeNode.model : ""
                    font.italic: true
                    color: "gray"
                    elide: Text.ElideMiddle
                    Layout.fillWidth: true
                }
                Label {
                    text: (activeNode && modelErrors[activeNode.id]) || ""
                    visible: text !== ""
                    color: "#F44336"
                    wrapMode: Text.Wrap
                    Layout.fillWidth: true
                }

                Label { text: qsTr("Mounted on:") }
                ComboBox {
                    id: parentCombo
                    Layout.fillWidth: true
                    model: {
                        let nodes = ["Scene"]
                        if (layout && activeNode) {
                            for (let i = 0; i < layout.sceneNodes.length; i++) {
                                let n = layout.sceneNodes[i]
                                if (n.id !== activeNode.id && !isMountedOn(n, activeNode.id)) {
                                    nodes.push(n.id)
                                }
                            }
                        }
                        return nodes
                    }
                    currentIndex: {
                        if (!activeNode) return 0
                        let p = (activeNode.parent === "" || !activeNode.parent) ? "Scene" : activeNode.parent
                        let idx = model.indexOf(p)
                        return idx >= 0 ? idx : 0
                    }
                    onActivated: {
                        let val = currentText === "Scene" ? "" : currentText
                        updateNode("parent", val)
                    }
                }
                
                Label { text: qsTr("Position (X, Y, Z):") }
                VectorField {
                    value: activeNode ? activeNode.offset : Qt.vector3d(0, 0, 0)
                    onEdited: (value) => updateNode("offset", value)
                }

                Label { text: qsTr("Size (X, Y, Z):") }
                VectorField {
                    value: activeNode ? activeNode.size : Qt.vector3d(1, 1, 1)
                    onEdited: (value) => updateNode("size", value)
                }

                Label { text: qsTr("Reference angle (X, Y, Z), degrees:") }
                VectorField {
                    value: activeNode ? activeNode.rotation : Qt.vector3d(0, 0, 0)
                    onEdited: (value) => updateNode("rotation", value)
                    hint: qsTr("Where the part points before any motion is added.\nAlso turns its motion axis and the parts mounted on it.")
                }

                Label {
                    text: qsTr("Hinge point (X, Y, Z): -0.5 and 0.5 are the edges of basic shapes, and the ends of an imported model's longest side")
                    wrapMode: Text.WordWrap
                    Layout.fillWidth: true
                }
                VectorField {
                    value: activeNode ? activeNode.pivot : Qt.vector3d(0, 0, 0)
                    onEdited: (value) => updateNode("pivot", value)
                }

                Label { text: qsTr("Model angle (X, Y, Z), degrees:") }
                VectorField {
                    value: activeNode ? activeNode.modelRotation : Qt.vector3d(0, 0, 0)
                    onEdited: (value) => updateNode("modelRotation", value)
                    hint: qsTr("Straightens a model that was drawn facing the wrong way.\nTurns only its shape, about the hinge point, not its motion axis\nor the parts mounted on it.")
                }

                Label { text: qsTr("Colour:") }
                ColorField {
                    shown: activeNode ? activeNode.color : ""
                    onEdited: (color) => updateNode("color", color)
                }

                CheckBox {
                    text: qsTr("See-through to show parts inside")
                    checked: activeNode ? activeNode.encloses : false
                    visible: activeNode && ["Dome.qml", "Pier.qml", "MountAzimuth.qml", "Tube.qml"].indexOf(activeNode.model) < 0
                    onToggled: updateNode("encloses", checked)
                }

                Label { text: qsTr("Highlighted with:") }
                ComboBox {
                    Layout.fillWidth: true
                    readonly property var names: {
                        let found = (caps ? caps.allPropertyLinks : []).map(link => link.split('.')[0])
                        if (activeNode && activeNode.controller) found.push(activeNode.controller)
                        return found.filter((name, i) => found.indexOf(name) === i)
                    }
                    model: [qsTr("What moves it")].concat(names)
                    readonly property int current: activeNode && activeNode.controller ? names.indexOf(activeNode.controller) + 1 : 0
                    currentIndex: current
                    onCurrentChanged: currentIndex = current
                    onActivated: (index) => updateNode("controller", index > 0 ? names[index - 1] : "")
                    ToolTip.text: qsTr("The controller this part belongs with. Clicking the part or the controller's panel highlights both.")
                    ToolTip.visible: hovered
                    ToolTip.delay: 500
                }

                Label { text: qsTr("Motion Type:") }
                ComboBox {
                    Layout.fillWidth: true
                    model: ["none", "rotation", "linear"]
                    currentIndex: model.indexOf(activeNode && activeNode.motion ? activeNode.motion.type : "none")
                    onActivated: {
                        let m = activeNode.motion || { axis: Qt.vector3d(0,1,0), mapping: {} }
                        m.type = currentText
                        updateNode("motion", m)
                    }
                }

                Label { text: qsTr("Motion Axis (X, Y, Z):") }
                VectorField {
                    enabled: !!activeNode && !!activeNode.motion && activeNode.motion.type !== "none"
                    value: activeNode && activeNode.motion ? activeNode.motion.axis : Qt.vector3d(0, 1, 0)
                    onEdited: (value) => updateNode("motion", { "axis": value })
                }
                
                Label { text: qsTr("Property:") }
                ComboBox {
                    Layout.fillWidth: true
                    model: caps ? caps.allPropertyLinks : []
                    currentIndex: model.indexOf(activeNode && activeNode.motion ? activeNode.motion.property : "")
                    onActivated: {
                        let m = activeNode.motion || { axis: Qt.vector3d(0,1,0), mapping: {} }
                        m.property = currentText
                        updateNode("motion", m)
                    }
                }

                Label { text: qsTr("Mapping (In Min / In Max):") }
                RowLayout {
                    TextField {
                        Layout.fillWidth: true
                        placeholderText: "In Min"
                        text: (activeNode && activeNode.motion && activeNode.motion.mapping) ? activeNode.motion.mapping.in_min : "0"
                        onEditingFinished: updateMapping("in_min", text)
                    }
                    TextField {
                        Layout.fillWidth: true
                        placeholderText: "In Max"
                        text: (activeNode && activeNode.motion && activeNode.motion.mapping) ? activeNode.motion.mapping.in_max : "1"
                        onEditingFinished: updateMapping("in_max", text)
                    }
                }

                Label { text: qsTr("Mapping (Out Min / Out Max):") }
                RowLayout {
                    TextField {
                        Layout.fillWidth: true
                        placeholderText: "Out Min"
                        text: (activeNode && activeNode.motion && activeNode.motion.mapping) ? activeNode.motion.mapping.out_min : "0"
                        onEditingFinished: updateMapping("out_min", text)
                    }
                    TextField {
                        Layout.fillWidth: true
                        placeholderText: "Out Max"
                        text: (activeNode && activeNode.motion && activeNode.motion.mapping) ? activeNode.motion.mapping.out_max : "1"
                        onEditingFinished: updateMapping("out_max", text)
                    }
                }

                Item { Layout.preferredHeight: 10 }

                Button {
                    text: qsTr("Delete Node")
                    Layout.fillWidth: true
                    palette.button: "red"
                    onClicked: {
                        if (activeNode) {
                            layout.removeSceneNode(activeNode.id)
                            inspectorRoot.removed() // not selectedNode = null: that would break its binding
                        }
                    }
                }
            }
        }
    }
    
    // LayoutConfig merges this into the node's existing mapping
    function updateMapping(key, text) {
        let number = parseFloat(text)
        if (isNaN(number)) return
        let mapping = { "type": "linear" }
        mapping[key] = number
        updateNode("motion", { "mapping": mapping })
    }

    function updateNode(key, value) {
        if (!activeNode) return
        let config = {}
        config[key] = value
        layout.updateSceneNode(activeNode.id, config)
    }
}
