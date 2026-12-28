// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D

// Base for the basic shapes (Box, Cylinder, Sphere, Prism, Walls). SceneNode sets the first
// group of properties, where a model has them, and applies size, angle and hinge point.
Node {
    id: node

    property string nodeId: ""
    property string partColor: ""
    property bool highlighted: false
    property bool alert: false
    property bool seeThrough: false

    property alias source: shape.source
    property alias geometry: shape.geometry
    property real meshScale: 1

    opacity: seeThrough ? 0.35 : 1.0

    Model {
        id: shape
        objectName: node.nodeId
        pickable: true
        readonly property bool clickThrough: node.seeThrough // clicks reach the parts inside first
        scale: Qt.vector3d(node.meshScale, node.meshScale, node.meshScale)
        materials: PrincipledMaterial {
            baseColor: node.highlighted ? "#ffb300" : node.alert ? "#F44336" : (node.partColor || "#a8adb3")
            emissiveFactor: node.highlighted ? Qt.vector3d(0.35, 0.22, 0) : Qt.vector3d(0, 0, 0)
            roughness: 0.7
            cullMode: PrincipledMaterial.NoCulling
        }
    }
}
