#ifndef ENGINE_UNK_800446B4_H
#define ENGINE_UNK_800446B4_H

#include "engine/objects/parts/unk_8011B778.h"
#include "engine/objects/parts/unk_80046E6C.h"

// An object's particle effect (unk_80044B78.cpp); its script part is in unk_80046E6C.h.
// Placeholder names throughout.

// A particle effect's data
struct Struct_80044CFC_Data {
    /* 0x00 */ int unk0[2];
    /* 0x08 */ unsigned char unk8[2];
    // Whether it starts emitting, emits, is a one shot, and starts at a random point
    /* 0x0A */ unsigned char unkA;
    /* 0x0B */ unsigned char unkB;
    /* 0x0C */ unsigned char unkC;
    /* 0x0D */ unsigned char unkD;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
};

// An object's particle effect: RenderWare particle emitters in its model's clump, that can be
// warmed up when it's switched on, stopped after one shot, and set from the scripts
class Struct_80044C10 : public Struct_8011B778, public Struct_8006C9A0 {
public:
    Struct_80044C10(Struct_80021F3C* o);
    // 0x80046CE8
    virtual ~Struct_80044C10() {}
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // 0x80046D6C
    // Its type
    virtual int fn_vt40() { return 4; }
    virtual bool fn_vt44();
    virtual void fn_vt18();
    // 0x80046D68
    virtual void fn_vt74() {}

    // Sets it up for o from data
    bool fn_80044CFC(Struct_80021F3C* o, Struct_80024768* data);
    // Warms the emitters up (again if restart)
    void fn_80044FD8(bool restart);
    // Starts and stops it emitting
    void fn_800454D4(bool on);

    // Whether it starts at a random point, warms up, starts emitting (unk58_20 when first
    // switched on), emits, is running, is a one shot
    /* 0x58:0 */ unsigned char unk58_80 : 1;
    /* 0x58:1 */ unsigned char unk58_40 : 1;
    /* 0x58:2 */ unsigned char unk58_20 : 1;
    /* 0x58:3 */ unsigned char unk58_10 : 1;
    /* 0x58:4 */ unsigned char unk58_08 : 1;
    /* 0x58:5 */ unsigned char unk58_04 : 1;
    /* 0x58:6 */ unsigned char unk58_02 : 1;
    /* 0x5C */ int unk5C;
    /* 0x60 */ int unk60;
    /* 0x64 */ int unk64;
};

#endif
