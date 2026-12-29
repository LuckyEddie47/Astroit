// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D

Node {
    id: root
    
    property var nodeData: ({})
    property var childrenMap: ({})
    property var sharedMaterials: ({})

    // See SceneComposer.rootIds
    property var childIds: []
    readonly property var childNodes: (nodeData && nodeData.id && childrenMap[nodeData.id]) || []
    onChildNodesChanged: {
        let ids = childNodes.map(n => n.id)
        if (JSON.stringify(ids) !== JSON.stringify(childIds)) childIds = ids
    }

    // A flap or roof that follows the shutter turns red if the shutter has a fault, along with
    // the parts mounted on it
    property bool parentAlert: false
    readonly property bool alert: parentAlert
        || (motionNode.followsShutter && motionNode.targetController.shutterStatus === "Error")

    // Tinted so it stands out: the part selected in the editor, or otherwise the parts of the
    // controller whose panel or part was clicked. Models get it through their own
    // "highlighted" property, if they have one.
    readonly property bool highlighted: {
        if (!nodeData || !nodeData.id) return false
        if (app.editorMode) return !!selectedSceneNode && selectedSceneNode.id === nodeData.id
        return focusedController !== "" && controllerOfNode(nodeData.id) === focusedController
    }
    
    // Static offset from parent
    position: (nodeData && nodeData.offset) ? nodeData.offset : Qt.vector3d(0, 0, 0)
    // Fixed angle; the motion is relative to it
    eulerRotation: (nodeData && nodeData.rotation) ? nodeData.rotation : Qt.vector3d(0, 0, 0)
    
    PhysicalRelationship {
        id: motionNode
        
        type: {
            if (!nodeData || !nodeData.motion) return PhysicalRelationship.Fixed;
            if (nodeData.motion.type === "rotation") return PhysicalRelationship.Rotation;
            if (nodeData.motion.type === "linear") return PhysicalRelationship.Linear;
            return PhysicalRelationship.Fixed;
        }
        
        axis: (nodeData && nodeData.motion && nodeData.motion.axis) ? nodeData.motion.axis : Qt.vector3d(0, 1, 0)
        propertyLink: (nodeData && nodeData.motion && nodeData.motion.property) ? nodeData.motion.property : ""
        mapping: (nodeData && nodeData.motion && nodeData.motion.mapping) ? nodeData.motion.mapping : ({})

        // Fade this node while its position data is stale. Opacity applies to the whole
        // branch, which is right: children mounted on it are shown in a stale position too.
        opacity: stale ? 0.35 : 1.0

        // The model, sized and moved so its hinge point is at the origin, which the motion turns
        // about, then turned by its own angle. Parts mounted on this one aren't in here, so its
        // size and angle don't affect them, and neither affects the axis of the motion.
        Node {
            eulerRotation: (nodeData && nodeData.modelRotation) ? nodeData.modelRotation : Qt.vector3d(0, 0, 0)

            Node {
                id: modelNode
                readonly property vector3d size: (nodeData && nodeData.size) ? nodeData.size : Qt.vector3d(1, 1, 1)
                readonly property vector3d pivot: (nodeData && nodeData.pivot) ? nodeData.pivot : Qt.vector3d(0, 0, 0)
                scale: size
                position: pivot.times(size).times(-1)
            }
        }
        
        // Handle QML models
        Loader {
            id: qmlModelLoader
            readonly property string model: (nodeData && nodeData.model) || ""
            readonly property bool imported: /\.(glb|gltf)$/i.test(model)
            // Why a part type can't be shown. ImportedModel then stands in for it.
            property string problem: ""
            onModelChanged: problem = ""
            source: {
                if (model === "" || model.startsWith("#") || /\.mesh$/i.test(model)) return "";
                if (imported || problem !== "") return "ImportedModel.qml";
                let url = layout.partUrl(model)
                return String(url) === "" ? "ImportedModel.qml" : url
            }
            // later, as this can happen while source is still being worked out
            function fail(reason) { Qt.callLater(() => { problem = reason }) }
            onStatusChanged: {
                if (status !== Loader.Error || problem !== "") return
                let component = Qt.createComponent(source)
                fail(qsTr("This part can't be loaded: %1").arg(component ? component.errorString().trim() : source))
            }
            onLoaded: {
                if (item && !(item instanceof Node)) {
                    fail(qsTr("This part can't be shown: it has to be a Node from QtQuick3D."))
                    return
                }
                if (item) {
                    if (!source.toString().endsWith("ImportedModel.qml")) setModelError(nodeData.id, "")
                    else if (!imported) item.problem = problem || qsTr("There is no part type called %1.").arg(model)
                    item.parent = modelNode
                    if (item.hasOwnProperty("partColor"))
                        item.partColor = Qt.binding(function() { return (nodeData && nodeData.color) || "" })
                    if (item.hasOwnProperty("nodeId")) item.nodeId = nodeData.id
                    if (item.hasOwnProperty("highlighted"))
                        item.highlighted = Qt.binding(function() { return root.highlighted })
                    // for models that enclose others: show what's inside while editing, or
                    // while other parts are highlighted
                    if (item.hasOwnProperty("seeThrough"))
                        item.seeThrough = Qt.binding(function() {
                            return (item.encloses === true || (!!nodeData && nodeData.encloses === true))
                                && (app.editorMode || (focusedController !== "" && !root.highlighted))
                        })
                    if (item.hasOwnProperty("alert"))
                        item.alert = Qt.binding(function() { return root.alert })
                    // for models with a moving part of their own, e.g. the dome's shutter
                    if (item.hasOwnProperty("controller"))
                        item.controller = Qt.binding(function() { return motionNode.targetController })
                    // imported models; last, as this loads the file
                    if (item.hasOwnProperty("source") && source.toString().endsWith("ImportedModel.qml"))
                        item.source = Qt.binding(function() { return qmlModelLoader.imported ? layout.modelUrl(qmlModelLoader.model) : "" })
                }
            }
        }

        // Handle direct Mesh/3D models
        Model {
            id: directModel
            parent: modelNode
            pickable: true
            objectName: (nodeData && nodeData.id) ? nodeData.id : ""
            visible: source !== ""
            source: {
                if (!nodeData || !nodeData.model) return "";
                let m = nodeData.model;
                if (m.endsWith(".qml")) return "";
                if (m.startsWith("#")) return m; // Built-in primitives
                if (m.endsWith(".mesh")) return m;
                return "";
            }
            materials: [ (root.highlighted ? sharedMaterials.selection : sharedMaterials.default) || null ]
        }
        
        // Origin visualization (Gizmo) - Only instantiated in Editor Mode
        Loader {
            id: gizmoLoader
            active: app.editorMode
            source: "SceneGizmo.qml"
            onLoaded: {
                if (item) {
                    item.parent = motionNode
                    item.nodeId = Qt.binding(function() { return nodeData ? nodeData.id : "" })
                    item.sharedMaterials = Qt.binding(function() { return root.sharedMaterials })
                }
            }
        }

        // Recursively instantiate children
        Instantiator {
            model: root.childIds
            
            delegate: Loader {
                source: "SceneNode.qml"
                onLoaded: {
                    if (item) {
                        item.parent = motionNode
                        item.nodeData = Qt.binding(function() { return root.childNodes.find(n => n.id === modelData) || null })
                        item.childrenMap = Qt.binding(function() { return root.childrenMap })
                        item.parentAlert = Qt.binding(function() { return root.alert })
                        item.sharedMaterials = Qt.binding(function() { return root.sharedMaterials })
                    }
                }
            }
        }
    }
}
