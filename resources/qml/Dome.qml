// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D
import QtQuick3D.Helpers

Node {
    id: node
    
    property string nodeId: ""

    // See-through while editing, so the parts inside and their axis arrows can be seen
    opacity: app.editorMode ? 0.35 : 1.0

    // The controller that turns the dome (set by SceneNode); its shutter is shown too
    property var controller: null
    readonly property string shutterStatus: controller ? controller.shutterStatus : "Unknown"
    // 0 closed to 100 open; undefined until the controller has reported a position
    readonly property var shutterPosition: controller ? controller.values.ShutterPosition : undefined
    readonly property bool shutterKnown: shutterPosition !== undefined

    // Resources
    PrincipledMaterial {
        id: domeMaterial
        baseColor: "white"
        metalness: 0.5
        roughness: 0.2
        cullMode: PrincipledMaterial.NoCulling
    }

    // Nodes:
    Model {
        id: dome
        objectName: node.nodeId
        pickable: true
        source: "meshes/dome_mesh.mesh"
        materials: [
            domeMaterial,
            domeMaterial,
            domeMaterial,
            domeMaterial,
            domeMaterial,
            domeMaterial
        ]
    }

    // Shutter: a curved panel over the slit (|x| < 0.25, from the front horizon to the zenith)
    // that slides up and over to the back of the dome
    PrincipledMaterial {
        id: shutterMaterial
        baseColor: node.shutterStatus === "Error" ? "#F44336" : "#b8c4d0"
        metalness: 0.2
        roughness: 0.4
        cullMode: PrincipledMaterial.NoCulling
    }

    Model {
        id: shutter
        objectName: node.nodeId
        pickable: true
        visible: node.controller !== null
        // position not known: a faint panel half way, so it reads as neither open nor closed
        opacity: node.shutterKnown ? 1.0 : 0.3
        materials: [ shutterMaterial ]

        property real openPercent: node.shutterKnown ? node.shutterPosition : 50
        eulerRotation.x: -0.9 * openPercent

        property bool animated: false // the first known position is shown at once
        Behavior on openPercent {
            enabled: shutter.animated
            NumberAnimation {
                // the status is polled every 5 s, so glide between reports while it moves
                duration: node.shutterStatus === "Opening" || node.shutterStatus === "Closing" ? 5000 : 1500
            }
        }
        Connections {
            target: node
            function onShutterKnownChanged() { Qt.callLater(function() { shutter.animated = node.shutterKnown }) }
        }
        Component.onCompleted: Qt.callLater(function() { shutter.animated = node.shutterKnown })

        geometry: ProceduralMesh {
            readonly property int rows: 48
            readonly property int columns: 8
            readonly property real radius: 1.012   // just outside the dome (radius 1)
            readonly property real halfWidth: 0.27 // overlaps the slit's edges
            readonly property real arc: 93         // degrees, a little past the zenith

            property var shell: {
                let points = [], normals = [], triangles = []
                for (let r = 0; r <= rows; r++) {
                    let angle = arc * r / rows * Math.PI / 180
                    for (let c = 0; c <= columns; c++) {
                        let x = halfWidth * (2 * c / columns - 1)
                        let ring = Math.sqrt(radius * radius - x * x)
                        let p = Qt.vector3d(x, ring * Math.sin(angle), ring * Math.cos(angle))
                        points.push(p)
                        normals.push(p.normalized())
                        if (r < rows && c < columns) {
                            let i = r * (columns + 1) + c, up = i + columns + 1
                            triangles.push(i, i + 1, up, up, i + 1, up + 1)
                        }
                    }
                }
                return { points: points, normals: normals, triangles: triangles }
            }
            positions: shell.points
            normals: shell.normals
            indexes: shell.triangles
        }
    }

    // Animations:
}
