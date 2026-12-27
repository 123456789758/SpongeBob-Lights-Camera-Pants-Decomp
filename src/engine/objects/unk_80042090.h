#ifndef ENGINE_UNK_80042090_H
#define ENGINE_UNK_80042090_H

#include "engine/objects/unk_8002CE84.h"
#include "game/rendering/unk_800AAD20.h"
#include "engine/rendering/unk_80304924.h"

struct RpClump;

// A bounding sphere
struct Struct_80042090_Sphere {
    /* 0x00 */ RwV3d unk0;
    /* 0x0C */ float unkC;
};

// An object's render part (unk_80042014.cpp): it's drawn while it's shown, calling a function
// first, and keeps the (at most 4) lights near it, and a tint.
class Struct_80042090 : public Struct_8002CE84 {
public:
    Struct_80042090(Struct_80021F3C* o, unsigned int rooms);
    // 0x80042690
    virtual ~Struct_80042090() {}
    // Releases it
    virtual void fn_vt0C();
    // 0x80023FE8
    // Its type
    virtual int fn_vt40() { return 0; }
    // Gets it ready to draw (false if it's hidden)
    virtual bool fn_vt44();
    // 0x800426F8
    // Its bounding sphere (false if it has none)
    virtual bool fn_vt48(Struct_80042090_Sphere* s) { return false; }
    // Tints it (or stops tinting it)
    virtual void fn_vt4C(bool on, unsigned char* rgba);
    // 0x80042700
    // Whether it's tinted
    virtual bool fn_vt50() { return unk2C_08; }
    // 0x80042720
    // Sets its model from a clump's data (true if it can have one)
    virtual bool fn_vt54(void* data) { return false; }
    // 0x8002CE8C
    // Its model's clump (0 if none)
    virtual RpClump* fn_vt58() { return 0; }
    // Finds the lights near it
    virtual void fn_vt5C();
    // 0x80042728
    virtual void fn_vt2C(float dt) {}

    // 0x80023FD4
    void fn_80023FD4(bool b) { unk2C_80 = b; }
    // 0x800615A0
    // Marks it to be shown or not (keeping whether it was)
    void fn_800615A0(bool b) {
        unk2C_40 = unk2C_80;
        unk2C_80 = b;
    }

    // Called before it's drawn
    /* 0x28 */ void (*unk28)();
    // Whether it's shown, whether it's lit by the lights near it, whether it still has to find
    // them, and whether it's tinted
    /* 0x2C:0 */ int unk2C_80 : 1;
    /* 0x2C:1 */ int unk2C_40 : 1;
    /* 0x2C:2 */ int unk2C_20 : 1;
    /* 0x2C:3 */ int unk2C_10 : 1;
    /* 0x2C:4 */ int unk2C_08 : 1;
    /* 0x30 */ int unk30;
    /* 0x34 */ unsigned char unk34[4];
    // The lights lighting it
    /* 0x38 */ Struct_800AAD20 unk38;
};

#endif
