#ifndef GAME_UNK_800B81F8_H
#define GAME_UNK_800B81F8_H

#include "engine/objects/unk_80027A14.h"

// An object with a rope part hanging from another object (the part and its scripts are made by
// unk_800C2C64.cpp). The names are made up.

// What it's made from
struct Struct_800B81F8_Data : public Struct_80027AC4 {
    // The name of the rope's mesh, which pad moves the climber, and the names of the object it
    // hangs from and of one more
    /* 0x78 */ const char* unk78;
    /* 0x7C */ int unk7C;
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
    /* 0x88 */ const char* unk88;
};

class Struct_800B81F8 : public Struct_80027A14 {
public:
    Struct_800B81F8(const Struct_80026CAC& h);
    virtual ~Struct_800B81F8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Stops its animation, then unloads it
    virtual bool fn_vt34();
    // Loads it, and plays the animation it was given
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();

    // Plays the animation it was given the name of
    void fn_800B84D4();

    /* 0x70 */ Struct_8009A2A8 unk70;
    /* 0x74 */ Struct_8009A2A8 unk74;
    /* 0x78 */ Struct_8009A2A8 unk78;
    /* 0x7C */ Struct_8009A2A8 unk7C;
    // Which pad moves the climber, whether no pad does, and the stick it's given in its place
    /* 0x80 */ int unk80;
    /* 0x84 */ bool unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
};

#endif
