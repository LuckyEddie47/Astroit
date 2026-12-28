// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick3D
import QtQuick3D.Helpers
import "shapes.js" as Shapes

// Triangular block with a square corner, at the front left
ShapePart {
    geometry: ProceduralMesh {
        readonly property var shape: Shapes.prism(-0.5)
        positions: shape.positions
        normals: shape.normals
        indexes: shape.indexes
    }
}
