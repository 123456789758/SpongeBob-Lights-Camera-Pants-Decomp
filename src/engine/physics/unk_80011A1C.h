#ifndef ENGINE_UNK_80011A1C_H
#define ENGINE_UNK_80011A1C_H

#include "engine/unk_types.h"

// 0x80011A1C
// Whether two boxes (min and max corners) overlap
inline bool fn_80011A1C(const Struct_80007C74* min0, const Struct_80007C74* max0,
                        const Struct_80007C74* min1, const Struct_80007C74* max1) {
    if (min0->x > max1->x || max0->x < min1->x) {
        return false;
    }
    if (min0->y > max1->y || max0->y < min1->y) {
        return false;
    }
    if (min0->z > max1->z || max0->z < min1->z) {
        return false;
    }
    return true;
}

#endif
