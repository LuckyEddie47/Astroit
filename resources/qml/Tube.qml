// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D

Node {
    id: node
    
    property string nodeId: ""
    property string partColor: "" // set by SceneNode; empty for the usual colour
    property bool highlighted: false // set by SceneNode

    // Resources
    PrincipledMaterial {
        id: tubeMaterial
        baseColor: node.highlighted ? "#ffb300" : (node.partColor || "white")
        emissiveFactor: node.highlighted ? Qt.vector3d(0.35, 0.22, 0) : Qt.vector3d(0, 0, 0)
        metalness: 0.0  // painted, so it stays white whichever way it points
        roughness: 0.5
        cullMode: PrincipledMaterial.NoCulling
    }

    // Nodes:
    Model {
        id: tube
        objectName: node.nodeId
        pickable: true
        source: "meshes/tube_mesh.mesh"
        materials: [
            tubeMaterial,
            tubeMaterial,
            tubeMaterial,
            tubeMaterial
        ]
    }

    // Animations:
}
