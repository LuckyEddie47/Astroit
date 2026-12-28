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
        id: mountMaterial
        baseColor: node.highlighted ? "#ffb300" : (node.partColor || "#1a1a2e")
        emissiveFactor: node.highlighted ? Qt.vector3d(0.35, 0.22, 0) : Qt.vector3d(0, 0, 0)
        metalness: 0.6
        roughness: 0.3
        cullMode: PrincipledMaterial.NoCulling
    }

    // Nodes:
    Model {
        id: mountAzimuth
        objectName: node.nodeId
        pickable: true
        source: "meshes/mountAzimuth_mesh.mesh"
        // This node's origin is where the telescope attaches: a child at offset 0 is held by
        // the top of the mount. The mount itself reaches down to the top of the pier (-0.15);
        // its top is just inside a tube of radius 0.05.
        scale: Qt.vector3d(1, 1.2, 1)
        y: -0.15
        materials: [
            mountMaterial,
            mountMaterial,
            mountMaterial,
            mountMaterial
        ]
    }

    // Animations:
}
