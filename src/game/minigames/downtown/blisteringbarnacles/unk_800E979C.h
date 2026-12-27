#ifndef GAME_UNK_800E979C_H
#define GAME_UNK_800E979C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/sound/unk_80047788.h"
#include "engine/math/unk_80093884.h"
#include "game/util/unk_80104D88_Matrix.h"

// Blistering Barnacles: The apparatus (unk_800E979C.cpp): the part that swings the two plates of
// the pulley, keeps the barnacles that fall and fly, and tells the scripts when they're lost, won
// or caught. Placeholder names throughout.

class gmMachine;

// A barnacle: the object it is, the object it is on, how it moves (and where it started and is
// headed), how long it's been flying, and how it spins
struct Struct_800EB7C0 {
    Struct_800EB7C0() {
        unk0 = 0;
        unk4 = 0;
        unk8.x = 0.0f;
        unk8.y = 0.0f;
        unk8.z = 0.0f;
        unk38 = 0.0f;
        unk3C = 0.0f;
        unk40 = 1.0f;
        unk44 = 1.0f;
        unk48 = 1;
        unk4C = 1.0f;
        unk50 = true;
    }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    // Its velocity
    /* 0x08 */ Struct_80007C74 unk8;
    // Where it started, and where it's headed
    /* 0x14 */ Struct_80007C74 unk14;
    /* 0x20 */ Struct_80007C74 unk20;
    /* 0x2C */ Struct_80007C74 unk2C;
    // How long it's flown, its turn and how fast it turns
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    // How many it counts for, and its size
    /* 0x48 */ int unk48;
    /* 0x4C */ float unk4C;
    // Whether it's one that hangs on the hull (it counts when it's caught)
    /* 0x50 */ bool unk50;
};

// The two plates and the pulley: the objects they're made of, where those are, and how the plates
// move
struct Struct_800E979C_Pulley {
    Struct_800E979C_Pulley() {
        unk0 = unk4 = unk8 = unkC = unk10 = 0;
        unk24[0] = unk24[1] = 0;
        unk68 = unk6C = unk70 = unk74 = unk78 = 1.0f;
        unk7C = 1.0f;
        unk80 = 1.0f;
        unk84 = 100.0f;
        unk88 = 0.0f;
        unk8C = 0.1f;
        unk90 = 0;
    }
    // The names of the objects it's set up from
    /* 0x00 */ const char* unk0;
    /* 0x04 */ const char* unk4;
    /* 0x08 */ const char* unk8;
    /* 0x0C */ const char* unkC;
    /* 0x10 */ const char* unk10;
    /* 0x14 */ const char* unk14;
    // The objects of the names
    /* 0x18 */ Struct_80026CAC unk18;
    /* 0x1C */ Struct_80026CAC unk1C;
    /* 0x20 */ Struct_80026CAC unk20;
    // The objects it's attached to
    /* 0x24 */ Struct_80026CAC unk24[2];
    // Where those objects are (relative to it)
    /* 0x2C */ Struct_80007C74 unk2C;
    /* 0x38 */ Struct_80007C74 unk38;
    /* 0x44 */ Struct_80007C74 unk44;
    /* 0x50 */ Struct_80007C74 unk50;
    /* 0x5C */ Struct_80007C74 unk5C;
    // How far apart the first two are
    /* 0x68 */ float unk68;
    // How far the left and right plates are lowered, and the most they can be
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    // How many objects it has
    /* 0x90 */ int unk90;
};

// The bucket sliding along the plates, and how it wobbles
struct Struct_800E979C_Bucket {
    Struct_800E979C_Bucket() {
        unk0 = 0.0f;
        unk4 = 0.0f;
        unk8 = 0.0f;
        unkC = 0.0f;
        unk10 = 0.0f;
        unk14 = 0.0f;
        unk18 = 0.0f;
        unk1C = 0.0f;
        unk20 = 0.0f;
        unk24 = 1.0f;
        unk28 = 1.0f;
        unk2C = 0;
    }
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    // How many barnacles are on the hull
    /* 0x2C */ int unk2C;
};

// The sounds of the plates and the bucket: the ones playing, how loud, how the plates are pulled, and
// the names of what pulls them
struct Struct_800E979C_Sounds {
    Struct_800E979C_Sounds() {
        unk0 = unk4 = unk8 = unkC = unk10 = unk14 = unk18 = 0;
        unk1C = unk20 = unk24 = unk28 = 0.0f;
        unk2C = unk30 = "";
    }
    // The sounds playing
    /* 0x00 */ Struct_800477D4* unk0;
    /* 0x04 */ Struct_800477D4* unk4;
    /* 0x08 */ Struct_800477D4* unk8;
    /* 0x0C */ Struct_800477D4* unkC;
    /* 0x10 */ Struct_800477D4* unk10;
    /* 0x14 */ Struct_800477D4* unk14;
    /* 0x18 */ Struct_800477D4* unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ Struct_8009A2A8 unk2C;
    /* 0x30 */ Struct_8009A2A8 unk30;
};

// The apparatus: two plates hung from a pulley, between the objects it's set up from. Barnacles
// fall off the hull into a bucket on one of the plates.
class Struct_800E979C : public Struct_8002CE84 {
public:
    Struct_800E979C();
    virtual ~Struct_800E979C();
    // Releases it
    virtual void fn_vt0C();
    // Switches it on: finds the objects it's set up from
    virtual bool fn_vt14();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);

    // Its object
    Struct_80021F3C* fn_object() { return Struct_80023F8C::unk4; }
    // The sound part of its object
    Struct_80047DF8* fn_soundPart() {
        return Struct_80023F8C::unk4->fn_80022EF4();
    }
    // Takes o as one of the objects it's attached to
    void fn_800EA28C(Struct_80021F3C* o);
    // The one of its two objects that isn't o
    Struct_80021F3C* fn_800EA2DC(Struct_80021F3C* o);
    // Places its plates, and what hangs from them
    void fn_800EA344();
    // Pulls the left and the right plate by x (with the name of what pulls)
    bool fn_800EADF0(const char* name, float x, float dt);
    bool fn_800EAEEC(const char* name, float x, float dt);
    // Swings the bucket
    void fn_800EAFE8(float dt);
    // Lets the barnacles in it fly out
    void fn_800EB1C0(float amount);
    // The bucket's swing
    float fn_800EB7B0();
    // Makes a barnacle from the object of that name (on m, put on the hull if kind is 0)
    Struct_800EB7C0* fn_800EB7C0(Struct_80104D88_Matrix* m, int kind, const char* name, Struct_80021F3C* parent);
    // Steps the barnacles on
    void fn_800EBDF0(float dt);
    void fn_800EC118(float dt);
    // Tells the scripts about the barnacle that hits the plate at pos
    void fn_800ED598(const Struct_80007C74* pos, Struct_80021F3C* o, float r, float dt);
    // Counts the barnacles above, below and between two heights
    void fn_800EDAF0(float lo, float hi);
    // Whether o is between them
    bool fn_800EDD5C(Struct_80021F3C* o, float lo, float hi);
    // Plays the sounds of the plates and bucket
    void fn_800EDF8C();

    /* 0x28 */ Struct_800E979C_Pulley unk28;
    // Where it is
    /* 0xC0 */ Struct_80104D88_Matrix unkC0;
    // Its sway
    /* 0x100 */ float unk100;
    /* 0x104 */ Struct_800E979C_Bucket unk104;
    // The barnacles flying, the ones falling and the ones lying in the bucket
    /* 0x134 */ Struct_80009A94<Struct_800EB7C0*> unk134;
    /* 0x144 */ Struct_80009A94<Struct_800EB7C0*> unk144;
    /* 0x154 */ Struct_80009A94<Struct_800EB7C0*> unk154;
    // The objects above the plate (the other objects in reach)
    /* 0x164 */ Struct_80009A94<Struct_80026CAC> unk164;
    // How many are below and above
    /* 0x174 */ int unk174;
    /* 0x178 */ int unk178;
    /* 0x17C */ Struct_800E979C_Sounds unk17C;
};

// What the apparatus is made from: the names of the objects it's set up from, and how it moves
struct Struct_800E9AE0 : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
    /* 0x88 */ const char* unk88;
    /* 0x8C */ const char* unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
};

// Makes the apparatus for o from its data
Struct_800E979C* fn_800E9AE0(Struct_80021F3C* o, Struct_800E9AE0* data);

// Registers the scripts' functions for objects of a_type
void fn_800EEE68(gmMachine* a_machine);

// A callback that does nothing (the object's render part calls it before it's drawn)
void fn_800EA1F4();

#endif
