// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

import QtQuick3D
import QtQuick3D.Helpers
import "shapes.js" as Shapes

// Four walls, open at the top and bottom
ShapePart {
    geometry: ProceduralMesh {
        readonly property var shape: Shapes.walls(0.04)
        positions: shape.positions
        normals: shape.normals
        indexes: shape.indexes
    }
}
