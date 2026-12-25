#ifndef GAME_UNK_800F5004_H
#define GAME_UNK_800F5004_H

#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_8002780C.h"

// Charge!: The lightning (unk_800F5004.cpp): the part that shows the lightning between two bones of
// the charge's object (unk_800F5918.cpp), and what it's made from. Placeholder names throughout.

class Struct_80042090;
class Struct_800A76D8;

// What the lightning's object is made from: its data's own part, after what every object's has
// (the first is the name of the animation its blender plays)
struct Struct_800F5094_Data : public Struct_800278BC {
    /* 0x6C */ const char* unk6C;
    /* 0x70 */ int unk70;
    // The bones the lightning starts at and ends at, the places they're turned and moved to, and
    // the name of the effect
    /* 0x74 */ const char* unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ const char* unk90;
    /* 0x94 */ const char* unk94;
    /* 0x98 */ const char* unk98;
    // How strong the player's thing has to be before it makes lightning, and how many of them
    // it makes at each of the three levels
    /* 0x9C */ float unk9C;
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ int unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ int unkB0;
};

// The lightning: it blends the object's two animations (empty and full) by how full the player's
// object is, and while it's full makes lightning between two of the object's bones
class Struct_800F5094 : public Struct_8002CE84 {
public:
    Struct_800F5094();
    virtual ~Struct_800F5094();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // 0x800F554C
    // Forgets the effect
    virtual void fn_vt18() { unk188 = 0; }

    /* 0x28 */ Struct_8001C9D4 unk28[2];
    /* 0x88 */ Struct_8001CAB8 unk88;
    /* 0x160 */ int unk160;
    /* 0x164 */ const char* unk164;
    /* 0x168 */ float unk168;
    /* 0x16C */ float unk16C;
    /* 0x170 */ float unk170;
    /* 0x174 */ float unk174;
    /* 0x178 */ float unk178;
    /* 0x17C */ float unk17C;
    /* 0x180 */ Struct_80026CAC unk180;
    /* 0x184 */ float unk184;
    /* 0x188 */ Struct_800A76D8* unk188;
    /* 0x18C */ const char* unk18C;
    /* 0x190 */ const char* unk190;
    /* 0x194 */ const char* unk194;
    /* 0x198 */ float unk198;
    /* 0x19C */ int unk19C;
    /* 0x1A0 */ float unk1A0;
    /* 0x1A4 */ int unk1A4;
    /* 0x1A8 */ float unk1A8;
    /* 0x1AC */ int unk1AC;
};

// Makes the lightning for o
Struct_800F5094* fn_800F5094(Struct_80021F3C* o, Struct_800F5094_Data* data);

// Makes the lightning's draw function (called before the object is drawn)
void fn_800F5558(Struct_80042090* part);

#endif
