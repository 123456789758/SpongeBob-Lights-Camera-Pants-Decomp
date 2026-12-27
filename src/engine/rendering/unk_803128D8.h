#ifndef ENGINE_UNK_803128D8_H
#define ENGINE_UNK_803128D8_H

#include "engine/objects/unk_8030D72C.h"

// RenderWare's texture: a raster, its names, and how it's filtered and addressed.

struct RwRaster;
struct RwTexDictionary;

struct RwTexture {
    /* 0x00 */ RwRaster* raster;
    /* 0x04 */ RwTexDictionary* dict;
    /* 0x08 */ RwLLLink lInDictionary;
    /* 0x10 */ char name[32];
    /* 0x30 */ char mask[32];
    /* 0x50 */ unsigned int filterAddressing;
    /* 0x54 */ int refCount;
};

#endif
