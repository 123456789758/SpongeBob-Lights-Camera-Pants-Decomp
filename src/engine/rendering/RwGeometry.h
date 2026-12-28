#ifndef ENGINE_RWGEOMETRY_H
#define ENGINE_RWGEOMETRY_H

// The file name is made up (the original's isn't known).
// RenderWare's geometry: what an atomic draws. The names are RenderWare's.

#include "engine/objects/RwObject.h"
#include "engine/rendering/RwMaterial.h"

struct RpTriangle;
struct RpMeshHeader;
struct RpMorphTarget;
struct RwResEntry;

struct RwTexCoords {
    /* 0x00 */ float u;
    /* 0x04 */ float v;
};

struct RpGeometry {
    /* 0x00 */ RwObject object;
    /* 0x08 */ unsigned int flags;
    /* 0x0C */ unsigned short lockedSinceLastInst;
    /* 0x0E */ short refCount;
    /* 0x10 */ int numTriangles;
    /* 0x14 */ int numVertices;
    /* 0x18 */ int numMorphTargets;
    /* 0x1C */ int numTexCoordSets;
    /* 0x20 */ RpMaterialList matList;
    /* 0x2C */ RpTriangle* triangles;
    /* 0x30 */ RwRGBA* preLitLum;
    /* 0x34 */ RwTexCoords* texCoords[8];
    /* 0x54 */ RpMeshHeader* mesh;
    /* 0x58 */ RwResEntry* repEntry;
    /* 0x5C */ RpMorphTarget* morphTarget;
};

#endif
