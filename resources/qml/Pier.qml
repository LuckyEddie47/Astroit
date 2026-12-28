// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D

Node {
    id: node
    
    property string nodeId: ""

    // Resources
    PrincipledMaterial {
        id: pierMaterial
        baseColor: "#333333"
        roughness: 0.8
        cullMode: PrincipledMaterial.NoCulling
    }

    // Nodes:
    Model {
        id: pier
        objectName: node.nodeId
        pickable: true
        source: "meshes/pier_mesh.mesh"
        // The mesh is 1 unit tall, as tall as the dome. Shorten it to stand from the foot of
        // the dome (-0.4) up to the bottom of a mount at the same offset (see MountAzimuth.qml).
        scale: Qt.vector3d(1, 0.25, 1)
        y: -0.4
        materials: [
            pierMaterial,
            pierMaterial,
            pierMaterial,
            pierMaterial
        ]
    }

    // Animations:
}
