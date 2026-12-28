#ifndef ENGINE_RWTEXTURE_H
#define ENGINE_RWTEXTURE_H

// The file name is made up (the original's isn't known).
// RenderWare's texture. The names are RenderWare's.

#include "engine/objects/RwObject.h"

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
