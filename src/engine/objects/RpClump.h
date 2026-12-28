#ifndef ENGINE_RPCLUMP_H
#define ENGINE_RPCLUMP_H

// This header is the project's own, not one of RenderWare's, and its file name is made up.
// It declares RenderWare's atomic (one geometry and how it's drawn) and clump (the atomics, lights
// and cameras of a model). The names are RenderWare's.

#include "engine/EngineTypes.h"
#include "engine/objects/RwObject.h"

struct RpClump;
struct RpGeometry;
struct RwResEntry;
struct RxPipeline;

// Where an atomic is between two of its morph targets
struct RpInterpolator {
    /* 0x00 */ int flags;
    /* 0x04 */ short startMorphTarget;
    /* 0x06 */ short endMorphTarget;
    /* 0x08 */ float time;
    /* 0x0C */ float recipTime;
    /* 0x10 */ float position;
};

struct RpAtomic {
    /* 0x00 */ RwObjectHasFrame object;
    /* 0x14 */ RwResEntry* repEntry;
    /* 0x18 */ RpGeometry* geometry;
    /* 0x1C */ RwSphere boundingSphere;
    /* 0x2C */ RwSphere worldBoundingSphere;
    /* 0x3C */ RpClump* clump;
    /* 0x40 */ RwLLLink inClumpLink;
    /* 0x48 */ RpAtomic* (*renderCallBack)(RpAtomic* atomic);
    /* 0x4C */ RpInterpolator interpolator;
    /* 0x60 */ unsigned short renderFrame;
    /* 0x62 */ unsigned short pad;
    /* 0x64 */ RwLinkList llWorldSectorsInAtomic;
    /* 0x6C */ RxPipeline* pipeline;
};

struct RpClump {
    /* 0x00 */ RwObject object;
    /* 0x08 */ RwLinkList atomicList;
    /* 0x10 */ RwLinkList lightList;
    /* 0x18 */ RwLinkList cameraList;
    /* 0x20 */ RwLLLink inWorldLink;
    /* 0x28 */ RpClump* (*callback)(RpClump* clump, void* data);
};

#endif
