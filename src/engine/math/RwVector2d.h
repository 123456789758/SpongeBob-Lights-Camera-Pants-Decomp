#ifndef ENGINE_RWVECTOR2D_H
#define ENGINE_RWVECTOR2D_H

// The file name is made up (the original's isn't known).
// RenderWare's 2D vector and bounding box. RwV2d and RwBBox are RenderWare's own names.

#include "engine/EngineTypes.h"

struct RwV2d {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
};

// The highest corner and the lowest
struct RwBBox {
    /* 0x00 */ RwV3d sup;
    /* 0x0C */ RwV3d inf;
};

#endif
