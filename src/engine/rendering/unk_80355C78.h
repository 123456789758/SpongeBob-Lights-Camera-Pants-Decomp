#ifndef ENGINE_UNK_80355C78_H
#define ENGINE_UNK_80355C78_H

#include "engine/rendering/unk_80304924.h"

// RenderWare's material (how part of a geometry looks), and a geometry's list of them.

struct RwTexture;
struct RxPipeline;

struct RwSurfaceProperties {
    /* 0x00 */ float ambient;
    /* 0x04 */ float specular;
    /* 0x08 */ float diffuse;
};

struct RpMaterial {
    /* 0x00 */ RwTexture* texture;
    /* 0x04 */ RwRGBA color;
    /* 0x08 */ RxPipeline* pipeline;
    /* 0x0C */ RwSurfaceProperties surfaceProps;
    /* 0x18 */ short refCount;
    /* 0x1A */ short pad;
};

struct RpMaterialList {
    /* 0x00 */ RpMaterial** materials;
    /* 0x04 */ int numMaterials;
    /* 0x08 */ int space;
};

#endif
