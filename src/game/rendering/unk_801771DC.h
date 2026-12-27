#ifndef GAME_UNK_801771DC_H
#define GAME_UNK_801771DC_H

#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"
#include "engine/memory/unk_8009597C.h"
#include "game/rendering/unk_800AF0F4.h"

// An atomic's data, as a macro (RenderWare's way for plugin data)
#define fn_atomicPluginData(atomic) ((Struct_800AF0F4*)((char*)(atomic) + lbl_804E6940))

// The renderer's passes (unk_801771DC.cpp, unk_80177750.cpp and unk_801786C8.cpp): the base every
// pass is, and the pass that draws atomics sorted by their materials. Placeholder names throughout.

struct RpAtomic;
struct RpMaterial;
struct RpGeometry;
struct RwCamera;
class Struct_80175B84;

// RenderWare's engine (only the parts used): the near plane of the screen's z, and the functions
// that set a render state and draw 2D immediate-mode primitives
struct Struct_80177104_Engine {
    /* 0x00 */ char unk0[0x18];
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ int (*unk20)(int state, void* value);
    /* 0x24 */ int (*unk24)(int state, void* value);
    /* 0x28 */ void* unk28[2];
    /* 0x30 */ int (*unk30)(int type, void* vertices, int count);
    /* 0x34 */ int (*unk34)(int type, void* vertices, int count, void* indices, int indexCount);
    /* 0x38 */ char unk38[0x134 - 0x38];
    /* 0x134 */ void* (*unk134)(unsigned int size, unsigned int hint);  // the allocator
    /* 0x138 */ void (*unk138)(void* p);
};
extern "C" Struct_80177104_Engine* RwEngineInstance;

// Sets a RenderWare render state
// (RwRenderStateSet)
inline void fn_setRenderState(int state, int value) {
    RwEngineInstance->unk20(state, (void*)value);
}

// What the pass below does to a material for one atomic, and what it had before (put back after)
struct Struct_801775A8 {
    /* 0x00 */ RpAtomic* unk0;
    /* 0x04 */ unsigned char unk4[4];  // the material's colour
    /* 0x08 */ int unk8;               // the material's data
    /* 0x0C */ float unkC;             // the environment map's coefficient
    /* 0x10 */ int unk10;              // whether it's applying (else putting back)
};

// A pass the renderer draws atomics (or immediate-mode primitives) in
class Struct_801771E0 {
public:
    Struct_801771E0(Struct_80175B84* renderer, int type, int flags);
    virtual ~Struct_801771E0();
    // Gets it ready for a new world
    virtual void fn_vt0C();
    // Starts the frame
    virtual int fn_vt10() = 0;
    // Draws what it has (returns how much)
    virtual int fn_vt14() = 0;
    // Starts drawing, and ends it
    virtual void fn_vt18();
    virtual void fn_vt1C();

    // Sets the render states for a material (false if they were already set for it)
    bool fn_80177378(RpMaterial* material, RpAtomic* atomic);
    // Changes an atomic's material the way the atomic asks, or puts it back
    void fn_801775A8(Struct_801775A8* state);

    /* 0x04 */ Struct_80175B84* unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ Struct_8009A2A8 unk10;  // its name
};

// An atomic waiting to be drawn, and the next one with the same key
struct Struct_80177750_Node {
    /* 0x00 */ RpAtomic* unk0;
    /* 0x04 */ Struct_80177750_Node* unk4;
};

// The pass that draws its atomics grouped by material: one list for each material, with a bit for
// each list that has atomics (types 0x10 and 0x90, and the base of 0x30)
class Struct_80177750 : public Struct_801771E0 {
public:
    Struct_80177750(Struct_80175B84* renderer, int type, int flags);
    virtual ~Struct_80177750();
    virtual void fn_vt0C();
    virtual int fn_vt10();
    virtual int fn_vt14();
    // Adds an atomic
    virtual RpAtomic* fn_vt20(RpAtomic* atomic);

    /* 0x14 */ unsigned int unk14;  // how many atomics
    /* 0x18 */ Struct_80095A70 unk18;
    /* 0x2C */ Struct_80009A94<Struct_80177750_Node*> unk2C;
    /* 0x3C */ Struct_80009A94<unsigned long> unk3C;
    /* 0x4C */ unsigned int unk4C;  // the lowest word of bits in use
    /* 0x50 */ unsigned int unk50;  // and the highest
};

#endif
