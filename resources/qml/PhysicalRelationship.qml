// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick
import QtQuick3D

Node {
    id: root
    
    enum Type {
        Rotation,
        Linear,
        Fixed // not "None": Node has a None of its own, which is 0, the same as Rotation
    }
    
    property int type: PhysicalRelationship.Rotation
    property vector3d axis: Qt.vector3d(0, 1, 0) // Default Y-axis
    property real value: 0 // Degrees for rotation, Meters for linear
    
    property string propertyLink: ""
    property var mapping: ({})
    
    property var targetController: null
    // true while the controller driving this motion isn't being updated (ControllerProxy::stale)
    readonly property bool stale: targetController ? targetController.stale : false
    property string targetPropertyName: ""
    readonly property bool followsShutter: !!targetController && targetPropertyName === "ShutterPosition"
    property string targetCommand: ""

    onPropertyLinkChanged: {
        // relinked: the old position means nothing now
        glide.stop();
        placed = false;
        value = 0;
        if (!propertyLink) {
            targetController = null;
            targetPropertyName = "";
            targetCommand = "";
            return;
        }
        
        var parts = propertyLink.split('.');
        if (parts.length < 2) return;
        
        var controllerName = parts[0];
        targetPropertyName = parts[1];
        
        // getProperty returns an empty map (still truthy) for unknown properties
        var propDef = caps ? caps.getProperty(controllerName, targetPropertyName) : null;
        targetCommand = (propDef && propDef.command) ? propDef.command : "";
        
        targetController = app.getController(controllerName);
        updateValue();
    }
    
    // Parsed value by property name; for a property added in capabilities.yaml, the reply
    // to its command. undefined until something is received.
    readonly property var rawValue: {
        if (!targetController || !targetPropertyName) return undefined;
        var values = targetController.values;
        return values[targetPropertyName] !== undefined ? values[targetPropertyName] : values[targetCommand];
    }
    onRawValueChanged: updateValue()

    // Not a movement, so don't glide: this is an edit, or the part has just been created and
    // was first placed without its mapping
    onMappingChanged: {
        placed = false
        updateValue()
    }

    function applyRawValue(rawValue) {
        // No data yet (or non-numeric): keep the current value
        if (rawValue === undefined || rawValue === null) return;
        var mapped = Number(valueMappingEngine.mapValue(rawValue, root.mapping));
        if (!isNaN(mapped)) moveTo(mapped);
    }

    // Positions arrive about once a second, so glide between them. Slightly longer than the
    // polling interval, so steady movement doesn't pause between updates.
    NumberAnimation {
        id: glide
        target: root
        property: "value"
        // the shutter's position comes every 5 s while it moves
        duration: !root.followsShutter ? 1100 : (["Opening", "Closing"].indexOf(root.targetController.shutterStatus) >= 0 ? 5000 : 1500)
    }
    property bool placed: false // the first position is shown at once

    function moveTo(position) {
        var distance = position - root.value;
        // The short way round: 359 to 1 degrees is a move of 2, not 358
        if (root.type === PhysicalRelationship.Rotation)
            distance -= 360 * Math.round(distance / 360);
        glide.stop();
        // Steps too small to see (a mount tracking the stars) aren't animated, so the scene
        // isn't redrawn continuously for them
        if (!placed || Math.abs(distance) < 0.05) {
            placed = true;
            root.value += distance;
            return;
        }
        glide.from = root.value;
        glide.to = root.value + distance;
        glide.start();
    }

    function updateValue() {
        applyRawValue(root.rawValue);
    }
    
    onValueChanged: {
        if (Math.abs(value - lastAppliedValue) > 0.0001) {
            updateTransform();
            lastAppliedValue = value;
        }
    }
    
    property real lastAppliedValue: -999999
    
    onAxisChanged: updateTransform()
    onTypeChanged: updateTransform()
    
    function updateTransform() {
        // Cache vectors to avoid repeated allocations
        let ax = axis.x;
        let ay = axis.y;
        let az = axis.z;
        let v = value;

        if (root.type === PhysicalRelationship.Rotation) {
            root.eulerRotation = Qt.vector3d(ax * v, ay * v, az * v)
            if (root.position.x !== 0 || root.position.y !== 0 || root.position.z !== 0)
                root.position = Qt.vector3d(0, 0, 0)
        } else if (root.type === PhysicalRelationship.Linear) {
            root.position = Qt.vector3d(ax * v, ay * v, az * v)
            if (root.eulerRotation.x !== 0 || root.eulerRotation.y !== 0 || root.eulerRotation.z !== 0)
                root.eulerRotation = Qt.vector3d(0, 0, 0)
        } else {
            if (root.position.x !== 0 || root.position.y !== 0 || root.position.z !== 0)
                root.position = Qt.vector3d(0, 0, 0)
            if (root.eulerRotation.x !== 0 || root.eulerRotation.y !== 0 || root.eulerRotation.z !== 0)
                root.eulerRotation = Qt.vector3d(0, 0, 0)
        }
    }
    
    Component.onCompleted: {
        updateTransform()
        updateValue()
    }
}
