#ifndef GAME_UNK_801786C8_H
#define GAME_UNK_801786C8_H

#include "engine/world/unk_80061BC0.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/text/unk_800A14C0.h"
#include "game/rendering/unk_80177750.h"
#include "game/system/unk_800C5BDC.h"

// The renderer's immediate-mode passes, and the base of the game's screen (unk_801786C8.cpp; the
// front end's screen built on it is in unk_80179FA4.cpp). Placeholder names throughout.

class Struct_802991A4;

// A render state set at a place among the primitives (3D and 2D)
struct Struct_80178CFC_State {
    /* 0x00 */ int unk0;  // how many primitives come before it
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};
struct Struct_8017946C_State {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// A primitive to draw: its type, how many vertices and indices it has, and the transform's flags
struct Struct_80178D84_Prim {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
};
struct Struct_801794F4_Prim {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// The pass that draws the primitives queued in the world (type 0x1000)
class Struct_801788E0 : public Struct_801771E0 {
public:
    Struct_801788E0(Struct_80175B84* renderer, int type, int flags);
    virtual ~Struct_801788E0();
    virtual int fn_vt10();
    virtual int fn_vt14();
    virtual void fn_vt18();

    // Sets a render state from here on
    void fn_80178CFC(int state, int value);
    // Adds a primitive and gives the vertices to fill in
    Struct_800A14C0_Vertex3D* fn_80178D84(int type, int numVerts, int flags);
    // The same with indices too
    Struct_800A14C0_Vertex3D* fn_80178E44(int type, int numVerts, int numIndices, int flags,
                                          unsigned short** indices);
    // Cuts the last primitive down to what was used (and takes it out if nothing was)
    void fn_80178F40(int numVerts, int numIndices);

    /* 0x14 */ int unk14;  // how many primitives have been added
    /* 0x18 */ Struct_80009A94<Struct_80178CFC_State> unk18;
    /* 0x28 */ Struct_80009A94<Struct_800A14C0_Vertex3D> unk28;
    /* 0x38 */ Struct_80009A94<unsigned short> unk38;
    /* 0x48 */ Struct_80009A94<Struct_80178D84_Prim> unk48;
};

// The pass that draws the primitives queued on the screen (type 0x2000)
class Struct_80179030 : public Struct_801771E0 {
public:
    Struct_80179030(Struct_80175B84* renderer, int type, int flags);
    virtual ~Struct_80179030();
    virtual int fn_vt10();
    virtual int fn_vt14();
    virtual void fn_vt18();

    // Sets a render state from here on
    void fn_8017946C(int state, int value);
    // Adds a primitive and gives the vertices to fill in
    Struct_800A14C0_Vertex2D* fn_801794F4(int type, int numVerts);

    /* 0x14 */ int unk14;
    /* 0x18 */ Struct_80009A94<Struct_8017946C_State> unk18;
    /* 0x28 */ Struct_80009A94<Struct_800A14C0_Vertex2D> unk28;
    /* 0x38 */ Struct_80009A94<unsigned short> unk38;
    /* 0x48 */ Struct_80009A94<Struct_801794F4_Prim> unk48;
};

// Switches a system's updates on or off, and its drawing
inline void fn_setSystemActive(Struct_8002A6E8* system, bool on) {
    // NON-MATCHING: first draft
    system->unkC = on;
    system->fn_vt1C(on);
}
inline void fn_setSystemShown(Struct_8002A6E8* system, bool on) {
    // NON-MATCHING: first draft
    system->unkD = on;
    system->fn_vt20(on);
}

// The game's screen: the level maker and the modules it runs, the state it's in (0 nothing, 1
// loading, 2 menus, 3 playing, 5 and up paused or over) and the scene it loaded
class Struct_8017990C : public Struct_800C8D3C {
public:
    Struct_8017990C();
    virtual ~Struct_8017990C();
    virtual void fn_8002A754();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt18();
    virtual bool fn_vt24(const char* name, int index);
    virtual void fn_vt28();
    virtual bool fn_vt2C(int state) = 0;

    // Hides the level
    void fn_80179D90();
    // Whether it can go to a state from the one it's in
    bool fn_80179DCC(int state);
    // Hides every system
    void fn_80179E80();
    // Clears the pad
    void fn_80179F2C();

    /* 0x10 */ Struct_80061BC0* unk10;
    /* 0x14 */ Struct_802991A4* unk14;
    /* 0x18 */ char unk18[0x20 - 0x18];
    /* 0x20 */ int unk20;
    /* 0x24 */ int unk24;
};

#endif
