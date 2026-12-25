#ifndef GAME_UNK_8014DBDC_H
#define GAME_UNK_8014DBDC_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"

// Goo-ladiators: The object the pinball rides on (type 0x48, unk_8014DBDC.cpp). Placeholder names
// throughout.

class Struct_801506B8;

// The object the pinball rides on (type 0x48): a player object that remembers where it started
class Struct_8014DBDC : public Struct_800B73C8 {
public:
    Struct_8014DBDC(const Struct_80026CAC& h);
    virtual ~Struct_8014DBDC();
    // Sets it up in world from data (and gives it its part)
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Puts its parts on the world's lists and takes them off
    virtual void fn_vt28();
    // Loads it and unloads it
    virtual bool fn_vt34();
    // Frees it (and puts itself on the table's list)
    virtual void fn_vt0C();
    virtual void fn_vt10();
    // Its type
    // 0x8014DEDC
    virtual unsigned int fn_vt44() { return 0x48; }

    // Remembers where it is and which way it's facing
    void fn_8014DE20();

    // The names of two bones it's attached to its hook by (the first, and the second)
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
    // Where it started, and which way it was facing
    /* 0x88 */ Struct_80007C74 unk88;
    /* 0x94 */ Struct_80007C74 unk94;
    // How high above its start the hook brings it
    /* 0xA0 */ float unkA0;
};

// The rider's part of the object o (0 if it has none)
Struct_801506B8* fn_8014DE5C(Struct_80021F3C* o);
// Whether the rider's part of o can be picked up
bool fn_8014DE64(const Struct_80021F3C* o);

#endif
