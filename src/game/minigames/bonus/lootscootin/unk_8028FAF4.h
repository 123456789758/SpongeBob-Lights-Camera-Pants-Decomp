#ifndef GAME_UNK_8028FAF4_H
#define GAME_UNK_8028FAF4_H

// Loot Scootin': The manager (unk_8028FAF4.cpp): the chests falling into the water, the things
// floating down with them and the cannonballs rolling about. Placeholder names throughout.

#include "engine/unk_types.h"
#include "engine/util/unk_8001FEB4.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/objects/unk_8002780C.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/unk_80027A14.h"

// Something sinking and bobbing: where it goes, how far it moves and whose it is
struct Struct_8028FAF4_Float {
    Struct_8028FAF4_Float(const Struct_80007C74& pos, float length, const Struct_80026CAC& h,
                          const Struct_80026CAC& source)
        : unk0(pos), unkC(length), unk14(h), unk18(source) {}

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ Struct_80026CAC unk14;
    /* 0x18 */ Struct_80026CAC unk18;
};

// A curve: unk0 t^2 + unk4 t + unk8
struct Struct_8028FAF4_Curve {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
};

// A chest thrown in, falling along a curve
struct Struct_8028FAF4_Fall {
    Struct_8028FAF4_Fall(const Struct_80026CAC& h, const Struct_80026CAC& source)
        : unk0(h), unk4(source), unk8(-1.0f), unkC(0.0f) {}

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ Struct_8028FAF4_Curve unk14;
    // When it was thrown, and how fast it sinks
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ Struct_80007C74 unk28;
    /* 0x34 */ bool unk34;
};

// Something a cannonball is touching, and how long before it can be hit again
struct Struct_8028FAF4_Hit {
    Struct_8028FAF4_Hit(const Struct_80026CAC& h, float t) : unk0(h), unk4(t) {}
    bool operator==(const Struct_80026CAC& h) const { return unk0 == h; }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
};

// A cannonball: where it was, and what it's touching
struct Struct_8028FAF4_Ball {
    Struct_8028FAF4_Ball(const Struct_80026CAC& h, const RwV3d& pos) : unk0(h), unk4(pos) {}

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80007C74 unk4;
    /* 0x10 */ Struct_8001FEB4<Struct_8028FAF4_Hit> unk10;
};

// Something carried along with the ship, at a place on it
struct Struct_8028FAF4_Carried {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x10 */ Struct_80104D88_Matrix unk10;
};

// What the level's object data gives the manager
struct Struct_8028FAF4_Params {
    /* 0x00 */ float unk0;  // how fast a chest sinks
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;          // how much the ship leans
    /* 0x10 */ const char* unk10;   // the sea's material
    /* 0x14 */ const char* unk14;   // the ship's object
    /* 0x18 */ const char* unk18;   // the chests' name prefix
    /* 0x1C */ const char* unk1C;   // the water's object
};

struct Struct_8028FBF0_Data : public Struct_800278BC {
    /* 0x6C */ char unk6C[0xC];
    /* 0x78 */ Struct_8028FAF4_Params unk78;
};

// The manager: a mode part of the level's manager object
class Struct_8028FAF4 : public Struct_8002CE84 {
public:
    // Makes the manager part with nothing thrown yet
    Struct_8028FAF4() : Struct_8002CE84(0, 4, 0)
    {
        unkC0 = 0;
        unkBC = false;
        unkB8 = 0.0f;
        unk58 = 0.0f;
        unkC4 = 3.4028235e38f;
        unkC8 = -3.4028235e38f;
        unkCC = 3.4028235e38f;
        unkD0 = -3.4028235e38f;
    }
    virtual ~Struct_8028FAF4();
    // Releases it
    virtual void fn_vt0C();
    // Sets it up
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    Struct_80007C74 fn_8028FE0C();
    void fn_8028FE64(Struct_80021F3C* o);
    void fn_8028FFE4(const Struct_80021F3C* source, const Struct_80007C74& pos,
                     const Struct_80009A94<Struct_80026CAC>& handles);
    void fn_80290304(const Struct_80021F3C* source, const Struct_80007C74& pos,
                     const Struct_80009A94<Struct_80026CAC>& handles);
    void fn_802905FC(Struct_8002CE84* source, const Struct_80009A94<Struct_80026CAC>& handles);
    void fn_802906EC(Struct_8002CE84* source, Struct_80026CAC h, float t);
    void fn_802909E0();
    Struct_80021F3C* fn_80290B7C();
    void fn_80290D00(Struct_80021F3C* o);
    void fn_80290D78(float dt);
    void fn_80291148(float dt);
    void fn_80291990(float dt);
    bool fn_80291E04(Struct_8028FAF4_Float& f, float dt);
    float fn_80292418();
    Struct_80021F3C* fn_8029246C();
    void fn_802924F4(Struct_80021F3C* o, bool floating);

    /* 0x28 */ Struct_80009A94<Struct_80026CAC> unk28;  // the players with a full stack
    /* 0x38 */ Struct_80009A94<Struct_8028FAF4_Float> unk38;
    /* 0x48 */ Struct_80009A94<Struct_8028FAF4_Fall> unk48;
    /* 0x58 */ float unk58;  // the time
    /* 0x5C */ Struct_8001FEB4<Struct_8028FAF4_Ball> unk5C;
    /* 0x6C */ Struct_8028FAF4_Params unk6C;
    /* 0x8C */ Struct_80009A94<Struct_8028FAF4_Carried> unk8C;
    /* 0x9C */ Struct_80009A94<Struct_80026CAC> unk9C;
    /* 0xAC */ Struct_80026CAC unkAC;
    /* 0xB0 */ Struct_80026CAC unkB0;
    /* 0xB4 */ Struct_80026CAC unkB4;
    /* 0xB8 */ float unkB8;  // the sea animation's length
    /* 0xBC */ bool unkBC;
    /* 0xC0 */ unsigned int unkC0;  // how many players there are
    // Where the chests are
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
};

// Makes o's manager part
Struct_8002CE84* fn_8028FBF0(Struct_80021F3C* o, Struct_8028FBF0_Data* data);
// The point above p on the near plane
Struct_80007C74 fn_80290BFC(const Struct_80007C74& p);

#endif
