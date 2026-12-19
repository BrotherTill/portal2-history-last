// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Stable, bounded partition. Only copy back if something overtook history.
template <class T, class Test> int reorder(T *items, int count, T *scratch, Test history) {
    int normal = 0, moved = 0;
    for (int i = 0; i < count; ++i) {
        if (history(items[i]))
            continue;
        if (normal != i)
            ++moved;
        scratch[normal++] = items[i];
    }
    if (!moved)
        return 0;
    for (int i = 0; i < count; ++i)
        if (history(items[i]))
            scratch[normal++] = items[i];
    for (int i = 0; i < count; ++i)
        items[i] = scratch[i];
    return moved;
}
