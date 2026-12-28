#ifndef ENGINE_RPLIGHT_H
#define ENGINE_RPLIGHT_H

// This header is the project's own, not one of RenderWare's, and its file name is made up.
// It declares RenderWare's light as the game reads it: its kind is object.object.subType, its frame
// object.object.parent. The names are RenderWare's.

#include "engine/objects/RwObject.h"
#include "engine/rendering/RwColor.h"

struct RpLight {
    /* 0x00 */ RwObjectHasFrame object;
    /* 0x14 */ float radius;
    /* 0x18 */ RwRGBAReal color;
    /* 0x28 */ float minusCosAngle;
    /* 0x2C */ RwLinkList WorldSectorsInLight;
    /* 0x34 */ RwLLLink inWorld;
    /* 0x3C */ unsigned short lightFrame;
    /* 0x3E */ unsigned short pad;
};

// 1 directional, 2 ambient, 0x80 point. A light lights atomics while its object's flags are 1.
inline int RpLightGetType(const RpLight* a_light) {
    return a_light->object.object.subType;
}

#endif
