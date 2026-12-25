#ifndef GAME_UNK_800B768C_H
#define GAME_UNK_800B768C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80011A9C.h"
#include "engine/objects/parts/unk_80042014.h"
#include "game/effects/unk_800A6FC4.h"

// A rope between two objects (an object, and the rope part it makes). The names are made up.

// What the rope object is made from
struct Struct_800B7D34_Data : public Struct_80022270 {
    // The name of the mesh's resource
    /* 0x60 */ const char* unk60;
    // The force on the rope, how many times it's solved a step, how many links it has, how long
    // each is, and how much longer it is
    // than the distance between its ends
    /* 0x64 */ Struct_80007C74 unk64;
    /* 0x70 */ int unk70;
    /* 0x74 */ unsigned int unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    // The names of the two objects it hangs between
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
};

// The rope part: a rope held at the two objects' positions (or at the first and a length away
// from it), kept inside a box
class Struct_800B768C : public Struct_8002CE84, public Struct_80011A9C {
public:
    Struct_800B768C(Struct_80021F3C* o, unsigned int links, const Struct_80007C74* force,
                    float length, float scale, int iterations)
        : Struct_8002CE84(o, 4, 0), Struct_80011A9C(links, force, iterations, length) {
        // NON-MATCHING: first draft
        unk9C = length;
        unkA0 = scale;
        for (int i = 0; i < 3; i++) {
            unkBF[i] = false;
            unkBC[i] = false;
        }
        unk94 = 0;
        unk98 = 0.0f;
    }
    // 0x800B8150
    virtual ~Struct_800B768C() {}
    // Lays the rope out between its ends, and lets it settle
    virtual bool fn_vt14();
    // Steps it on by dt (or waits to if it's held)
    virtual void fn_vt2C(float dt);
    // 0x800B8118
    // Releases it
    virtual void fn_vt0C() { delete this; }
    // 0x800B8114
    // Does nothing
    virtual void fn_vt18() {}

    // Moves the rope's ends to the objects and steps it, if it's waiting to
    void fn_800B797C();
    // Sets how far along an axis the rope can go (one end and the other)
    void fn_800B79C0(int axis, bool min, bool max, float limit);
    // Moves the rope's ends to the objects and steps it, keeping it in the box
    void fn_800B79F8();

    // Whether to wait, and how long for
    /* 0x94 */ unsigned char unk94;
    // Sets how long each of its links is
    void fn_setLength(float length) {
        unk9C = length;
        for (unsigned int i = 0; i < unk30.unk4; i++) {
            unk30.unk0[i].unk8 = unk9C;
        }
    }

    /* 0x98 */ float unk98;
    // How long a link is, and how much longer the rope is than the distance between its ends (0 for
    // links of a fixed length)
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    // The box it's kept in, and which sides of it are set
    /* 0xA4 */ RwV3d unkA4;
    /* 0xB0 */ RwV3d unkB0;
    /* 0xBC */ bool unkBC[3];
    /* 0xBF */ bool unkBF[3];
};

// An object that's a rope between two objects (found by name): the part it makes keeps the rope,
// and a mesh is drawn through the rope's points
class Struct_800B7D34 : public Struct_80021F3C {
public:
    Struct_800B7D34(const Struct_80026CAC& h);
    virtual ~Struct_800B7D34();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Lets go of its mesh
    virtual bool fn_vt34();
    // Finds the objects it hangs between and its mesh
    virtual void fn_vt0C();
    // 0x800B810C
    virtual unsigned int fn_vt44() { return 0x25; }

    // Copies the rope's points into the mesh
    void fn_800B8040();
    // 0x800B80E8
    // What its render part calls before it draws
    static void fn_800B80E8(Struct_80042090* part) {
        static_cast<Struct_800B7D34*>(part->Struct_80023F8C::unk4)->fn_800B8040();
    }

    // The objects at its ends, and their names
    /* 0x70 */ Struct_80026CAC unk70;
    /* 0x74 */ Struct_80026CAC unk74;
    /* 0x78 */ Struct_8009A2A8 unk78;
    /* 0x7C */ Struct_8009A2A8 unk7C;
    // Which of its resources the mesh is, and the mesh
    /* 0x80 */ int unk80;
    /* 0x84 */ Struct_800A76D8* unk84;
};

#endif
