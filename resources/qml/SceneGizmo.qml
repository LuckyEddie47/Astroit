// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D

Node {
    id: root
    
    property string nodeId: ""
    property var sharedMaterials: ({})
    
    // Selection highlight
    Model {
        visible: selectedSceneNode && selectedSceneNode.id === nodeId
        source: "#Cube"
        scale: Qt.vector3d(0.011, 0.011, 0.011)
        opacity: 0.1
        materials: [ sharedMaterials.selection || null ]
    }

    // Axis arrows from the node's origin, in scene units (the dome's radius is 1).
    // Built-in shapes are 100 units across, hence the division.
    readonly property real shaftLength: 0.54 // just longer than half the tube, so its arrow shows
    readonly property real shaftWidth: 0.012
    readonly property real headLength: 0.06
    readonly property real headWidth: 0.04

    component Arrow: Node {
        id: arrow
        // all nodes' axes, or just the selected node's: several nodes can share one origin
        visible: !selectedSceneNode || selectedSceneNode.id === root.nodeId
        property var material: null
        Model {
            source: "#Cylinder"
            scale: Qt.vector3d(root.shaftWidth, root.shaftLength, root.shaftWidth).times(0.01)
            y: root.shaftLength / 2
            materials: [ arrow.material ]
        }
        Model {
            source: "#Cone"
            scale: Qt.vector3d(root.headWidth, root.headLength, root.headWidth).times(0.01)
            y: root.shaftLength
            materials: [ arrow.material ]
        }
    }

    Arrow { material: sharedMaterials.y || null }                          // Y, green
    Arrow { material: sharedMaterials.x || null; eulerRotation.z: -90 }    // X, red
    Arrow { material: sharedMaterials.z || null; eulerRotation.x: 90 }     // Z, blue
}
