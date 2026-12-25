#ifndef GAME_UNK_8015CD60_H
#define GAME_UNK_8015CD60_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "game/players/unk_800BE874.h"

// Order Up: The kitchen hand's part (unk_8015CD60.cpp): the character that walks along four places,
// takes the burger, fries and drink trays' food and serves it, with seventeen animations and nine
// states, and the script functions registered for it. The names are made up.

class gmMachine;
class gmThread;
class Struct_8016275C;
class Struct_80161FC4;
struct Struct_80165060_Order;

// Makes m a matrix that scales by d (the identity for 1, all zeroes for 0)
// (inlined wherever it's used; it has no address of its own)
inline void fn_setScale(RwMatrix& m, float d) {
    // NON-MATCHING: first draft
    m.unk0.x = d;
    m.unk10.x = 0.0f;
    m.unk20.x = 0.0f;
    m.unk30.x = 0.0f;
    m.unk0.y = 0.0f;
    m.unk10.y = d;
    m.unk20.y = 0.0f;
    m.unk30.y = 0.0f;
    m.unk0.z = 0.0f;
    m.unk10.z = 0.0f;
    m.unk20.z = d;
    m.unk30.z = 0.0f;
    m.unkC = 0;
    m.unk1C = 0;
    m.unk2C = 0;
    m.unk3C = 0;
}

// Copies a RenderWare matrix into the engine's matrix class
// (inlined wherever it's used; it has no address of its own)
inline void fn_copyMatrix(Struct_80007BC8* out, const RwMatrix* m) {
    // NON-MATCHING: first draft
    out->unk0.x = m->unk0.x;
    out->unk0.y = m->unk0.y;
    out->unk0.z = m->unk0.z;
    out->unkC = m->unkC;
    out->unk10.x = m->unk10.x;
    out->unk10.y = m->unk10.y;
    out->unk10.z = m->unk10.z;
    out->unk1C = m->unk1C;
    out->unk20.x = m->unk20.x;
    out->unk20.y = m->unk20.y;
    out->unk20.z = m->unk20.z;
    out->unk2C = m->unk2C;
    out->unk30.x = m->unk30.x;
    out->unk30.y = m->unk30.y;
    out->unk30.z = m->unk30.z;
    out->unk3C = m->unk3C;
}

// A place the kitchen hand walks to: the name of the object that marks it, and where that is
struct Struct_8015CDE4_Point {
    // (inlined into the makers; it has no address of its own)
    Struct_8015CDE4_Point(const char* name) {
        // NON-MATCHING: first draft
        unk10.unkC = 0;
        unk0 = name;
        fn_setScale(unk10, 0.0f);
    }
    /* 0x00 */ const char* unk0;
    /* 0x10 */ Struct_80031DC8_Matrix unk10;
};

// How long one of the three food stations takes to serve, how far in it is, whether it has started
// (until then it's still waiting), and the food it put on the tray
struct Struct_8015CDE4_Station {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ bool unk8;
    /* 0x0C */ Struct_80021F3C* unkC;
};

// What a kitchen hand is made from
struct Struct_8015CDE4_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ float unkC8;
    // The names of its four places
    /* 0xCC */ const char* unkCC[4];
    // The names of the food it puts on a tray (one for each of the three stations)
    /* 0xDC */ const char* unkDC;
    /* 0xE0 */ const char* unkE0;
    /* 0xE4 */ const char* unkE4;
    // How long each station takes
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    // The bone the tray hangs from, and its turn (in degrees)
    /* 0xF8 */ const char* unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ const char* unk120;
    /* 0x124 */ float unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ float unk12C;
    /* 0x130 */ float unk130;
};

// The kitchen hand's part: its seventeen animations (idle, carrying a tray, and start/idle/action/
// end for the burger, fries and drink stations), the place it's at, and the state it's in:
// 0 idle, 1 and 2 moving to the next place, 3 and 4 and 5 serving the three stations, 6 serving
// the tray, 7 picking up the tray, 8 waiting for the object's script
class Struct_8015CD60 : public Struct_800BE874 {
public:
    // (inlined into the maker; it has no address of its own)
    Struct_8015CD60() {
        // NON-MATCHING: first draft
        unk3F0.unkC = 0;
        unk448.unk0 = 0;
        unk39C = 8;
        unk440 = 0;
        unk3D4 = 0;
        unk450 = 2;
        unk454 = false;
        unk3AC = 0;
        unk488 = 4;
        unk48C = 0.5f;
        unk490 = 0.0f;
        unk498 = false;
    }
    // Its animations (and how many). Declared first: the vtable is emitted where this is defined
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual ~Struct_8015CD60();
    // Steps it on by dt: runs the state it's in
    virtual void fn_vt2C(float dt);
    // Switches it on: finds where its places are
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Sets up its animations
    virtual void fn_vt58();

    // The state it's waiting at, and the state it's in
    void fn_8015D430();
    void fn_8015D568(int state, bool now);
    void fn_8015D77C(int kind, Struct_8015CDE4_Station* station);
    void fn_8015D888();
    void fn_8015DA74();
    void fn_8015DBF0();
    void fn_8015E0DC();
    void fn_8015E3D4(float dt);
    void fn_8015EC28(float dt);
    void fn_8015F42C(float dt);
    void fn_8015FC7C();
    void fn_801601DC();
    void fn_80160820(int kind);
    void fn_80160DE4(bool back);
    void fn_80161134(const char* what, int kind);
    void fn_801613A0(float progress);
    // The food manager's part (0 if it hasn't been found)
    Struct_8016275C* fn_80161B10();

    /* 0x39C */ int unk39C;
    /* 0x3A0 */ float unk3A0;
    /* 0x3A4 */ float unk3A4;
    /* 0x3A8 */ float unk3A8;
    // The order it is filling
    /* 0x3AC */ Struct_80165060_Order* unk3AC;
    /* 0x3B0 */ int unk3B0;
    /* 0x3B4 */ Struct_8015CDE4_Point* unk3B4[4];
    /* 0x3C4 */ float unk3C4;
    /* 0x3C8 */ float unk3C8;
    /* 0x3CC */ float unk3CC;
    /* 0x3D0 */ int unk3D0;
    // The tray it is carrying
    /* 0x3D4 */ Struct_80161FC4* unk3D4;
    /* 0x3D8 */ float unk3D8;
    /* 0x3DC */ const char* unk3DC;
    /* 0x3E0 */ const char* unk3E0;
    /* 0x3E4 */ const char* unk3E4;
    /* 0x3E8 */ const char* unk3E8;
    /* 0x3F0 */ Struct_80031DC8_Matrix unk3F0;
    /* 0x430 */ Struct_80007C74 unk430;
    /* 0x43C */ const char* unk43C;
    /* 0x440 */ int unk440;
    /* 0x444 */ const char* unk444;
    /* 0x448 */ Struct_80026CAC unk448;
    /* 0x44C */ int unk44C;
    /* 0x450 */ int unk450;
    /* 0x454 */ bool unk454;
    /* 0x458 */ Struct_8015CDE4_Station unk458;
    /* 0x468 */ Struct_8015CDE4_Station unk468;
    /* 0x478 */ Struct_8015CDE4_Station unk478;
    /* 0x488 */ int unk488;
    /* 0x48C */ float unk48C;
    /* 0x490 */ float unk490;
    /* 0x494 */ float unk494;
    /* 0x498 */ bool unk498;
    /* 0x49C */ Struct_8001C9D4 unk49C[17];
};

// Makes the kitchen hand's part for o from data
Struct_8015CD60* fn_8015CDE4(Struct_80021F3C* o, Struct_8015CDE4_Data* data);

// The script's functions for the kitchen hand
int fn_801618A4(gmThread* a_thread);
int fn_801619F4(gmThread* a_thread);

// Gives the kitchen hand's functions to the scripts
void fn_80161AE0(gmMachine* a_machine);

#endif
