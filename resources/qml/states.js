// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

.pragma library

// Colour for a property that is a state rather than a number; "" if the word isn't known
function color(text) {
    switch (text) {
    case "Open": return "#4CAF50"
    case "Closed":
    case "Error": return "#F44336"
    case "Opening":
    case "Closing":
    case "Stopped": return "#FFC107"
    case "East":
    case "West": return "#2196F3"
    case "None":
    case "Unknown": return "#9E9E9E"
    }
    return ""
}
