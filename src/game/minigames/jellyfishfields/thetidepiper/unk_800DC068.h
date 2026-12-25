#ifndef GAME_UNK_800DC068_H
#define GAME_UNK_800DC068_H

#include "engine/objects/unk_80027A14.h"
#include "engine/objects/unk_80021BB0.h"

// The Tide Piper: The jellyfish (unk_800DC068.cpp and the start of unk_800DC2D4.cpp): the object,
// the data it's made from, and the scripts' functions for its thrust part. Placeholder names
// throughout.

class Struct_800DB18C;

// What the jellyfish is made from: its name and how its thrust part works
struct Struct_800DC068_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    // How far through the thrust animation thrusting starts and stops, how fast the movement part
    // speeds up then and the rest of the time
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    // The thrust animation's name
    /* 0x8C */ const char* unk8C;
    // How the object is squashed: the squash at the start and the end, and when it's most squashed
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
};

// The jellyfish: an object (kind 0x2D) with a thrust part that makes it squash as it thrusts
class Struct_800DC068 : public Struct_80027A14 {
public:
    Struct_800DC068(const Struct_80026CAC& h);
    virtual ~Struct_800DC068();
    // Sets it up in world from data (and gives it its thrust part)
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Loads it and unloads it
    virtual bool fn_vt34();
    // Frees it
    virtual void fn_vt0C();
    // 0x800DC2BC
    // Its kind
    virtual unsigned int fn_vt44() { return 0x2D; }

    // Takes the scale out of its matrix, and plays its animation
    void fn_800DC20C();
    void fn_800DC27C();

    // How much its model is scaled along each axis
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    // The name of the animation it plays
    /* 0x7C */ Struct_8009A2A8 unk7C;
};

#endif
