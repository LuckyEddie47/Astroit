// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

.pragma library

// Step between scale marks: a round number giving at most maxSteps of them. Angles get
// steps that divide a circle.
function step(range, maxSteps) {
    let least = range / maxSteps
    if (range >= 45 && range % 45 === 0)
        for (let angle of [5, 10, 15, 30, 45, 90]) if (angle >= least) return angle
    let power = Math.pow(10, Math.floor(Math.log10(least)))
    for (let digit of [1, 2, 5]) if (digit * power >= least * 0.999) return digit * power
    return 10 * power
}

// Scale label without floating point noise
function label(value) { return String(Number(value.toFixed(3))) }
