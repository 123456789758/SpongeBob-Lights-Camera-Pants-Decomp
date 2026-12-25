#ifndef GAME_UNK_80175B84_H
#define GAME_UNK_80175B84_H

#include "engine/unk_types.h"
#include "engine/math/unk_80093398.h"
#include "game/rendering/unk_800AAD20.h"
#include "game/rendering/unk_800AB6D8.h"

// The renderer of the world (unk_80175B84.cpp): it keeps the passes the atomics are drawn in (each
// atomic carries the pass it's in), the animated materials, the lights and the view's frustum.
// Placeholder names throughout.

struct RpWorld;
struct RpAtomic;
struct RpClump;
struct RwCamera;
class Struct_801771E0;

// The renderer of the world: the passes (unk_801771DC.cpp and the units after it), the animated
// materials, the world and the camera it draws with, the frustum, the fog and the lights
class Struct_80175B84 {
public:
    Struct_80175B84() {
        // NON-MATCHING: first draft
        unk4C = 0;
        unk50 = 0;
        unkF0 = 0;
        unkF8 = 0;
        unkF4 = 0;
        unkD14 = 0;
    }
    ~Struct_80175B84();

    // Starts the passes' frame
    bool fn_80175F98();
    // Gives the clump's atomics their render callback, and the animated materials their data
    bool fn_80176220(RpClump* clump, int x);
    // Adds a pass of a type (type is one of 0x10, 0x11, 0x30, 0x90, 0x1000 and 0x2000)
    Struct_801771E0* fn_80176274(int type, int flags);
    // Starts a frame drawn with a camera (stamp says which frame it is), and draws it
    bool fn_80176448(RwCamera* camera, int stamp);
    bool fn_801764F0();
    Struct_800ABC78* fn_materials() { return &unk10; }
    // Fills the screen with a colour, and draws the bars over and under a picture of the given
    // aspect
    void fn_80176D10(const float* colour);
    void fn_80176F04(float aspect);

    /* 0x00 */ Struct_80009A94<Struct_801771E0*> unk0;
    /* 0x10 */ Struct_800ABC78 unk10;
    /* 0x4C */ RpWorld* unk4C;
    // The camera it's drawing with
    /* 0x50 */ RwCamera* unk50;
    // The view's frustum, whether it's used (a portal's) and the frame the atomics are drawn in
    /* 0x54 */ Struct_80093398 unk54;
    /* 0xF0 */ int unkF0;
    /* 0xF4 */ unsigned int unkF4;
    // Whether the atomics are drawn in fog, how far the fog is and its colour
    /* 0xF8 */ int unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ unsigned int unk100;
    /* 0x104 */ unsigned int unk104;
    /* 0x108 */ Struct_800AAF34 unk108;
    /* 0xD04 */ Struct_80009A94<Struct_800AAD20> unkD04;
    /* 0xD14 */ int unkD14;
};

// The renderer's singleton (made once), and its accessor
Struct_80175B84* fn_80175B84();
bool fn_80175E68();
Struct_80175B84* fn_80176014();

// The atomic render callback the renderer gives each atomic, and the one that sets it up
extern "C" {
RpAtomic* fn_80176670(RpAtomic* atomic);
RpAtomic* fn_8017601C(RpAtomic* atomic, void* data);
}

#endif
