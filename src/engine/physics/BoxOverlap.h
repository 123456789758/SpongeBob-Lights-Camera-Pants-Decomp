#ifndef ENGINE_BOXOVERLAP_H
#define ENGINE_BOXOVERLAP_H

// The file name is made up (the original's isn't known).
// The overlap test of two boxes given by their corners. The names are made up.

#include "engine/EngineTypes.h"

// 0x80011A1C
inline bool MinMaxBoxesOverlap(const Vector3* a_min, const Vector3* a_max, const Vector3* a_otherMin,
                               const Vector3* a_otherMax) {
    if (a_min->x > a_otherMax->x || a_max->x < a_otherMin->x) {
        return false;
    }
    if (a_min->y > a_otherMax->y || a_max->y < a_otherMin->y) {
        return false;
    }
    if (a_min->z > a_otherMax->z || a_max->z < a_otherMin->z) {
        return false;
    }
    return true;
}

#endif
