// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick3D
import QtQuick3D.Helpers
import "shapes.js" as Shapes

// Triangular block: a triangle in plan. Turned on its side, a pitched roof.
ShapePart {
    geometry: ProceduralMesh {
        readonly property var shape: Shapes.prism(0)
        positions: shape.positions
        normals: shape.normals
        indexes: shape.indexes
    }
}
