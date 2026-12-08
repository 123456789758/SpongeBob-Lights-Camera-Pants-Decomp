#ifndef ENGINE_UNK_80042014_H
#define ENGINE_UNK_80042014_H

#include "engine/unk_80021BB0.h"

// An object's render part (unk_80042014.cpp). Placeholder names throughout.

class gmMachine;

// A bounding sphere
struct Struct_80042090_Sphere {
    RwV3d unk0;
    float unkC;
};

// The lights lighting a part (0xFF for none)
union Struct_80042090_Lights {
    unsigned int unk0;
    unsigned char unk0b[4];

    // The index of light (-1 if it's not one of them)
    int fn_800AAD20(unsigned char light) const;
};

// An object's render part: it's drawn while it's shown, calling a function first, and keeps the
// (at most 4) lights near it, and a tint.
class Struct_80042090 : public Struct_8002CE84 {
public:
    Struct_80042090(Struct_80021F3C* o, unsigned int rooms);
    virtual ~Struct_80042090() {}
    virtual void fn_vt2C(float dt) {}
    // Releases it
    virtual void fn_vt0C();
    // Its type
    virtual int fn_vt40() { return 0; }
    // Gets it ready to draw (false if it's hidden)
    virtual bool fn_vt44();
    // Its bounding sphere (false if it has none)
    virtual bool fn_vt48(Struct_80042090_Sphere* s) { return false; }
    // Tints it (or stops tinting it)
    virtual void fn_vt4C(bool on, const unsigned char* rgba);
    // Whether it's tinted
    virtual bool fn_vt50() { return unk2C_08; }
    virtual bool fn_vt54() { return false; }
    // Its model's clump (0 if none)
    virtual void* fn_vt58() { return 0; }
    // Finds the lights near it
    virtual void fn_vt5C();

    void fn_80023FD4(bool b) { unk2C_80 = b; }
    // Marks it to be shown or not (keeping whether it was)
    void fn_800615A0(bool b) {
        unk2C_40 = unk2C_80;
        unk2C_80 = b;
    }

    // Called before it's drawn
    void (*unk28)();
    // Whether it's shown, whether it's lit by the lights near it, whether it still has to find
    // them, and whether it's tinted
    int unk2C_80 : 1;
    int unk2C_40 : 1;
    int unk2C_20 : 1;
    int unk2C_10 : 1;
    int unk2C_08 : 1;
    int unk30;
    unsigned char unk34[4];
    Struct_80042090_Lights unk38;
};

// Makes an object's render part (draw is called before it's drawn)
Struct_80042090* fn_80042014(Struct_80021F3C* o, void (*draw)());
// Registers the scripts' functions for render parts
void fn_80042664(gmMachine* a_machine, int a_type);

#endif
