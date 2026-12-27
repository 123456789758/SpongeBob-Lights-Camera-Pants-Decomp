#ifndef ENGINE_UNK_80309484_H
#define ENGINE_UNK_80309484_H

#include "engine/unk_types.h"

// RenderWare's 2D vector, and its bounding box (the highest corner and the lowest).

struct RwV2d {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
};

struct RwBBox {
    /* 0x00 */ RwV3d sup;
    /* 0x0C */ RwV3d inf;
};

#endif
