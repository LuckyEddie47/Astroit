// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

.pragma library

// Flat-shaded meshes for ProceduralMesh. Each fits a cube from -0.5 to 0.5, so a part's
// size is its size in scene units.

function mesh() {
    return { positions: [], normals: [], indexes: [] }
}

// Corners anticlockwise as seen from outside
function addFace(m, corners) {
    let normal = corners[1].minus(corners[0]).crossProduct(corners[2].minus(corners[0])).normalized()
    let first = m.positions.length
    for (let corner of corners) {
        m.positions.push(corner)
        m.normals.push(normal)
    }
    for (let i = 2; i < corners.length; i++) m.indexes.push(first, first + i - 1, first + i)
}

// outline: [x, z] corners, anticlockwise seen from above (x right, z towards the viewer)
function addColumn(m, outline, bottom, top) {
    let low = outline.map(p => Qt.vector3d(p[0], bottom, p[1]))
    let high = outline.map(p => Qt.vector3d(p[0], top, p[1]))
    for (let i = 0; i < outline.length; i++) {
        let next = (i + 1) % outline.length
        addFace(m, [low[i], low[next], high[next], high[i]])
    }
    addFace(m, high)
    addFace(m, low.slice().reverse())
}

// A triangle in plan, with one flat side to the front (+z) and its point at the back, at
// apexX: 0 for the middle, -0.5 for a square corner at the front left
function prism(apexX) {
    let m = mesh()
    addColumn(m, [[-0.5, 0.5], [0.5, 0.5], [apexX, -0.5]], -0.5, 0.5)
    return m
}

// Four walls, open at the top and bottom
function walls(thickness) {
    let m = mesh(), o = 0.5, i = 0.5 - thickness
    addColumn(m, [[-o, o], [o, o], [o, i], [-o, i]], -o, o)      // front
    addColumn(m, [[-o, -i], [o, -i], [o, -o], [-o, -o]], -o, o)  // back
    addColumn(m, [[-o, i], [-i, i], [-i, -i], [-o, -i]], -o, o)  // left
    addColumn(m, [[i, i], [o, i], [o, -i], [i, -i]], -o, o)      // right
    return m
}
