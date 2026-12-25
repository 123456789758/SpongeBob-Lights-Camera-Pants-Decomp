#ifndef GAME_UNK_80218D18_H
#define GAME_UNK_80218D18_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"

class gmMachine;
class gmThread;

// Surf Resc-Goo: The whirlpool part, with the items swirling in it (unk_80218D18.cpp). The names
// are made up.

// The points an item is worth, and how far out its band starts
struct Struct_80219850_Band {
    /* 0x00 */ int unk0;   // points
    /* 0x04 */ int unk4;   // points if it's a good one
    /* 0x08 */ float unk8;  // how far along the band starts
};

// What the whirlpool's made from
struct Struct_80218D9C_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;  // its script
    /* 0x64 */ Struct_80219850_Band unk64[4];
    /* 0x94 */ float unk94;  // the horizon
    /* 0x98 */ float unk98;  // the wave's height
    /* 0x9C */ float unk9C;  // how long it takes
    /* 0xA0 */ float unkA0;  // how long it is
};

// An item floating towards the whirlpool
struct Struct_80219850 {
    // Inline; only used by the whirlpool's script functions
    Struct_80219850(float speed) {
        unk4 = 0;
        unk0.unk0 = 0;
        unk8 = 0;
        unkC = false;
        unk1C = false;
        unk10.x = speed;
        unk10.y = 0.0f;
        unk10.z = 0.0f;
        unk1D = false;
    }

    /* 0x00 */ Struct_80026CAC unk0;  // its object
    /* 0x04 */ int unk4;              // its band
    /* 0x08 */ int unk8;              // its points
    /* 0x0C */ bool unkC;             // in the whirlpool
    /* 0x10 */ Struct_80007C74 unk10;  // its speed
    /* 0x1C */ bool unk1C;            // a good one
    /* 0x1D */ bool unk1D;            // gone
};

// Where the whirlpool is and how it pulls
struct Struct_80218D9C_Pool {
    // Inline in the factory
    Struct_80218D9C_Pool() {
        // NON-MATCHING: first draft
        unk0.unk0 = 0;
        unk4 = unk8 = 0.0f;
        unkC = unk10 = 0.0f;
        unk14.x = unk14.y = unk14.z = 0.0f;
    }

    /* 0x00 */ Struct_80026CAC unk0;   // the whirlpool's object
    /* 0x04 */ float unk4;             // inner radius
    /* 0x08 */ float unk8;             // outer radius
    /* 0x0C */ float unkC;             // how fast it swirls
    /* 0x10 */ float unk10;            // how fast it draws in
    /* 0x14 */ Struct_80007C74 unk14;  // where it was
};

// The whirlpool: the object's mode part
class Struct_80218D9C : public Struct_8002CE84 {
public:
    Struct_80218D9C();
    virtual ~Struct_80218D9C();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // The object it's a part of
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }

    // Moves the items
    void fn_80218FB0(float dt);
    // Frees an item and its object
    void fn_80219850(Struct_80219850* item);
    // Whether the item with the object is still to be had
    bool fn_802198D0(Struct_80026CAC h);
    // Takes all the items out (or marks them gone)
    void fn_80219974(bool keep);
    // Where a cast of the strength lands, and the item it catches on the way down
    Struct_80026CAC fn_80219A70(float power, float range, Struct_80007C74& start,
                                Struct_80007C74& target);
    // The item in range of the target, moving the target onto it
    Struct_80026CAC fn_80219AE4(float range, Struct_80007C74& target, const Struct_80007C74& from);
    // Takes out the item nearest p, if one's in range
    Struct_80219850* fn_80219DE4(float range, const Struct_80007C74& p);
    // An item for the computer to go for
    Struct_80026CAC fn_8021A028(Struct_80026CAC exclude);
    // How far along the item is (0 to 1)
    float fn_8021A158(Struct_80026CAC h);
    // The water's height at z
    float fn_8021A28C(float z);

    /* 0x28 */ Struct_80218D9C_Pool unk28;
    /* 0x48 */ Struct_80009A94<Struct_80219850*> unk48;
    /* 0x58 */ float unk58;  // the time
    /* 0x5C */ float unk5C;  // the wave's height
    /* 0x60 */ float unk60;  // how long it takes
    /* 0x64 */ float unk64;  // how long it is
    /* 0x68 */ Struct_80219850_Band unk68[4];
    /* 0x98 */ float unk98;  // the horizon
    /* 0x9C */ float unk9C;  // where the water starts
};

// Makes a whirlpool for o
Struct_80218D9C* fn_80218D9C(Struct_80021F3C* o, Struct_80218D9C_Data* data);
// Registers the whirlpool's script functions, gets the whirlpool of a script's object, and calls a
// script function with a point
void fn_8021A868(gmMachine* m);
Struct_80218D9C* fn_8021A898(gmThread* a_thread);
void fn_8021AA00(Struct_80021F3C* o, const char* name, const float* pos);

// The whirlpool's script functions
int fn_8021A2F8(gmThread* a_thread);
int fn_8021A538(gmThread* a_thread);

#endif
