#ifndef ENGINE_RWPTANK_H
#define ENGINE_RWPTANK_H

// The file name is made up (the original's isn't known).
// RenderWare's particle tank: the data its atomic points to, at the plugin's offset. The names are
// RenderWare's.

#include "engine/math/RwMatrix.h"
#include "engine/math/RwVector2d.h"
#include "engine/rendering/RwColor.h"
#include "engine/rendering/RwGeometry.h"

struct RpAtomic;
struct RpPTankData;
struct RpPTANKInstanceSetupData;

// One kind of the particles' data: where it starts and the step to the next particle
struct RpPTankLockStruct {
    /* 0x00 */ unsigned char* data;
    /* 0x04 */ int stride;
};

struct RpPTankFormatDescriptor {
    /* 0x00 */ int numClusters;
    /* 0x04 */ int stride;
    /* 0x08 */ int dataFlags;
};

struct RpPTankData {
    /* 0x00 */ void* data;
    /* 0x04 */ RpPTankLockStruct clusters[9];
    /* 0x4C */ void* userData;
    /* 0x50 */ RpPTankFormatDescriptor format;
    /* 0x5C */ unsigned int srcBlend;
    /* 0x60 */ unsigned int dstBlend;
    /* 0x64 */ int vertexAlphaBlend;
    /* 0x68 */ RwV2d cCenter;
    /* 0x70 */ RwV2d cSize;
    /* 0x78 */ float cRotate;
    /* 0x7C */ RwRGBA cColor;
    /* 0x80 */ RwRGBA cVtxColor[4];
    /* 0x90 */ RwTexCoords cUV[4];
    /* 0xB0 */ RwMatrixTag cMatrix;
};

struct RpPTankCallBacks {
    /* 0x00 */ void* (*alloc)(RpPTankData*, int, unsigned int, unsigned int);
    /* 0x04 */ int (*create)(RpAtomic*, RpPTankData*, int, unsigned int, unsigned int);
    /* 0x08 */ int (*instance)(RpAtomic*, RpPTankData*, int, unsigned int);
    /* 0x0C */ int (*render)(RpAtomic*, RpPTankData*, int);
};

struct RpPTankAtomicExtPrv {
    /* 0x00 */ int maxPCount;
    /* 0x04 */ int actPCount;
    /* 0x08 */ int isAStructure;
    /* 0x0C */ void* rawdata;
    /* 0x10 */ RpAtomic* (*defaultRenderCB)(RpAtomic*);
    /* 0x14 */ RpPTankCallBacks ptankCallBacks;
    /* 0x24 */ void (*insSetupCB)(RpPTANKInstanceSetupData*, RpAtomic*, RpPTankData*, int, unsigned int);
    /* 0x28 */ void (*insPosCB)(RpPTankLockStruct*, RwV3d*, RwV3d*, int, RpPTankData*);
    /* 0x2C */ void (*insUVCB)(RpPTankLockStruct*, int, RpPTankData*);
    /* 0x30 */ void (*insColorsCB)(RpPTankLockStruct*, int, RpPTankData*);
    /* 0x34 */ void (*insNormalsCB)(RpPTankLockStruct*, int, RpPTankData*);
    /* 0x38 */ void (*insEndingCB)(RpPTANKInstanceSetupData*, RpAtomic*, RpPTankData*, int, unsigned int);
    /* 0x3C */ unsigned int lockFlags;
    /* 0x40 */ unsigned int instFlags;
    /* 0x44 */ unsigned int platFlags;
    /* 0x48 */ RpPTankData publicData;
};

#endif
