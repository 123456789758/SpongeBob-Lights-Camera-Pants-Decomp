#ifndef GAME_UNK_800B71D4_H
#define GAME_UNK_800B71D4_H

#include "engine/objects/unk_80027A14.h"

// The player object type that plays an animation of its own (unk_800B71D4.cpp). The names are made
// up.

// What the object below is made from: the name of its animation
struct Struct_800B71D4_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
};

// A player object type that plays an animation of its own (type 1)
class Struct_800B71D4 : public Struct_80027A14 {
public:
    Struct_800B71D4(const Struct_80026CAC& h);
    virtual ~Struct_800B71D4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
    // Plays its animation from the start
    void fn_800B7370();

    // The name of the animation
    /* 0x70 */ const char* unk70;
};

#endif
