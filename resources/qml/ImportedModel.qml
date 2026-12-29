// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D
import QtQuick3D.AssetUtils

// A glTF model loaded from a file. Shown centred, with its longest side 1 unit, whatever units
// it was made in, so size and hinge point work much as they do for the basic shapes.
Node {
    id: node

    // Set by SceneNode, source last
    property string nodeId: ""
    property string partColor: "" // replaces the model's own materials
    property bool highlighted: false
    property bool alert: false
    property bool seeThrough: false
    property url source
    // Set instead of source when this only stands in for a part that can't be shown
    property string problem: ""

    readonly property bool clickThrough: seeThrough
    property bool failed: false
    property var models: [] // { model, materials } for each Model in the file

    opacity: seeThrough ? 0.35 : 1.0

    readonly property bool tinted: highlighted || alert || partColor !== ""
    onTintedChanged: applyMaterials()

    PrincipledMaterial {
        id: tint
        baseColor: node.highlighted ? "#ffb300" : node.alert ? "#F44336" : (node.partColor || "white")
        emissiveFactor: node.highlighted ? Qt.vector3d(0.35, 0.22, 0) : Qt.vector3d(0, 0, 0)
        roughness: 0.7
        cullMode: PrincipledMaterial.NoCulling
    }

    function applyMaterials() {
        for (let entry of models)
            entry.model.materials = tinted ? entry.materials.map(() => tint) : entry.materials
    }

    function collectModels(parent, found) {
        for (let child of parent.children) {
            if (child instanceof Model) {
                child.pickable = true
                child.objectName = node.nodeId
                found.push({ model: child, materials: Array.from(child.materials) })
            }
            if (child instanceof Node) collectModels(child, found)
        }
        return found
    }

    function loaded() {
        let error = ""
        models = []
        if (problem !== "") {
            error = problem
        } else if (loader.status === RuntimeLoader.Success) {
            models = collectModels(loader, [])
            applyMaterials()
            if (models.length === 0) error = qsTr("There are no shapes in this model that can be shown.")
        } else {
            error = String(source) === "" ? qsTr("The model's file is missing.") : loader.errorString
        }
        failed = error !== ""
        setModelError(nodeId, error)
    }

    onSourceChanged: {
        loader.source = source
        loaded() // loading is done by now: RuntimeLoader isn't asynchronous
    }
    // A missing file leaves source empty, so onSourceChanged never runs. Not if it has been set
    // since: reading the materials again could take the tint for the model's own.
    Component.onCompleted: Qt.callLater(() => { if (String(source) === "") loaded() })

    Node {
        readonly property vector3d low: loader.bounds.minimum
        readonly property vector3d high: loader.bounds.maximum
        readonly property real longest: Math.max(high.x - low.x, high.y - low.y, high.z - low.z)
        readonly property real fit: longest > 0 ? 1 / longest : 1
        visible: longest > 0 // the bounds are known one frame after loading
        scale: Qt.vector3d(fit, fit, fit)
        position: low.plus(high).times(-fit / 2)

        RuntimeLoader { id: loader }
    }

    // Stands in for a model that can't be shown, so the part can still be found and selected
    Model {
        objectName: node.nodeId
        visible: node.failed
        pickable: visible
        source: "#Cube"
        scale: Qt.vector3d(0.01, 0.01, 0.01)
        opacity: 0.5
        materials: PrincipledMaterial { baseColor: node.highlighted ? "#ffb300" : "#F44336" }
    }
}
