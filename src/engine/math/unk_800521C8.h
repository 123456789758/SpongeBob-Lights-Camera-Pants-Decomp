#ifndef ENGINE_UNK_800521C8_H
#define ENGINE_UNK_800521C8_H

#include "engine/math/unk_8030503C.h"
#include "engine/unk_types.h"

// 0x800521C8
// A matrix's at axis and position
inline void fn_800521C8(const RwMatrixTag* m, Struct_80007C74* out) {
    out->x = m->at.x;
    out->y = m->at.y;
    out->z = m->at.z;
}
// 0x800521E4
inline void fn_800521E4(const RwMatrixTag* m, Struct_80007C74* out) {
    out->x = m->pos.x;
    out->y = m->pos.y;
    out->z = m->pos.z;
}

#endif
