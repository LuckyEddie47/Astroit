// SPDX-FileCopyrightText: 2026 Ed Lee
// SPDX-License-Identifier: GPL-3.0-only

#ifndef WINDOWGEOMETRY_H
#define WINDOWGEOMETRY_H

#include <QList>
#include <QRect>

namespace Astroit {

// Where to reopen a window saved at `saved`, given the usable area of each screen (primary
// first). It stays where it was if enough of its top edge is on a screen to see and drag it;
// otherwise (a display was removed or its resolution changed) it's centred on the first screen,
// no bigger than that screen. Returns an invalid rect if there's nothing saved.
inline QRect restoredWindowGeometry(const QRect& saved, const QList<QRect>& screens)
{
    if (!saved.isValid() || screens.isEmpty()) return saved;

    const QRect topEdge(saved.x(), saved.y(), saved.width(), qMin(40, saved.height()));
    for (const QRect& screen : screens) {
        const QRect visible = topEdge.intersected(screen);
        if (visible.width() >= qMin(100, saved.width()) && visible.height() >= topEdge.height() / 2)
            return saved;
    }

    QRect moved(QPoint(0, 0), saved.size().boundedTo(screens.first().size()));
    moved.moveCenter(screens.first().center());
    return moved;
}

} // namespace Astroit

#endif // WINDOWGEOMETRY_H
