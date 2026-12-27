#ifndef ENGINE_UNK_8035550C_H
#define ENGINE_UNK_8035550C_H

#include "engine/objects/unk_8030D72C.h"
#include "engine/rendering/unk_80304924.h"

// RenderWare's light: its kind is its object's subType, its frame its object's parent.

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

#endif
