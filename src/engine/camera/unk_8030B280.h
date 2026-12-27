#ifndef ENGINE_UNK_8030B280_H
#define ENGINE_UNK_8030B280_H

#include "engine/objects/unk_8030D72C.h"
#include "engine/math/unk_8030503C.h"
#include "engine/math/unk_80309484.h"

// RenderWare's camera: its projection, its view matrix, the rasters it draws into, its view window
// and offset, its clipping planes and the frustum they make.

struct RwRaster;

enum RwCameraProjection {
    rwNACAMERAPROJECTION = 0,
    rwPERSPECTIVE = 1,
    rwPARALLEL = 2,
    rwCAMERAPROJECTIONFORCEENUMSIZEINT = 0x7FFFFFFF
};

struct RwPlane {
    /* 0x00 */ RwV3d normal;
    /* 0x0C */ float distance;
};

struct RwFrustumPlane {
    /* 0x00 */ RwPlane plane;
    /* 0x10 */ unsigned char closestX;
    /* 0x11 */ unsigned char closestY;
    /* 0x12 */ unsigned char closestZ;
    /* 0x13 */ unsigned char pad;
};

struct RwCamera {
    /* 0x00 */ RwObjectHasFrame object;
    /* 0x14 */ RwCameraProjection projectionType;
    /* 0x18 */ RwCamera* (*beginUpdate)(RwCamera* camera);
    /* 0x1C */ RwCamera* (*endUpdate)(RwCamera* camera);
    /* 0x20 */ RwMatrixTag viewMatrix;
    /* 0x60 */ RwRaster* frameBuffer;
    /* 0x64 */ RwRaster* zBuffer;
    /* 0x68 */ RwV2d viewWindow;
    /* 0x70 */ RwV2d recipViewWindow;
    /* 0x78 */ RwV2d viewOffset;
    /* 0x80 */ float nearPlane;
    /* 0x84 */ float farPlane;
    /* 0x88 */ float fogPlane;
    /* 0x8C */ float zScale;
    /* 0x90 */ float zShift;
    /* 0x94 */ RwFrustumPlane frustumPlanes[6];
    /* 0x10C */ RwBBox frustumBoundBox;
    /* 0x124 */ RwV3d frustumCorners[8];
};

#endif
