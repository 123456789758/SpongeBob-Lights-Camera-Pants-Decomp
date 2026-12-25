#ifndef GAME_UNK_8016CE00_H
#define GAME_UNK_8016CE00_H

#include "engine/objects/unk_80021BB0.h"
#include "game/objects/unk_80127590.h"

// Goo-ladiators: The object of type 0x4E (unk_8016CE00.cpp): an object like the animation blend's,
// with the goo launcher (unk_8016B468.cpp) as its mode part. The names are made up.

// The object of type 0x4E
class Struct_8016CE00 : public Struct_80127590 {
public:
    Struct_8016CE00(const Struct_80026CAC& h, int type);
    virtual ~Struct_8016CE00();
    // Sets it up in world from data, and makes the launcher
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Puts its frame back at the origin before releasing it
    virtual void fn_vt0C();
    // 0x8016D000
    // Its type
    virtual unsigned int fn_vt44() { return 0x4E; }

    // The name that came from its data
    /* 0x70 */ const char* unk70;
};

// Gets the object's mode part (the launcher of an object of type 0x4E, the rider's part of a rider)
void* fn_8016CFF8(Struct_80021F3C* o);

#endif
