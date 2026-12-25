#ifndef GAME_UNK_800F5B18_H
#define GAME_UNK_800F5B18_H

#include "game/players/unk_800B608C.h"

// Tethered & Weathered: The kite (unk_800F5B18.cpp): the object of type 0x3B, which finds the rope
// and the walker it's tied to when it starts, and what it's made from. Placeholder names
// throughout.

// What the kite is made from: its data's own part, after what every object's has
struct Struct_800F5B18_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x64];
    // The name of the walker's object it flies from, the number it pairs with the walker's, and
    // the names of the bones it's tied to the rope's handle and the walker by
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ int unkC8;
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ const char* unkD0;
    /* 0xD4 */ int unkD4;
    /* 0xD8 */ const char* unkD8;
};

// The kite: it keeps the names it was made from, and the handles of the rope and the walker
class Struct_800F5B18 : public Struct_800B73C8 {
public:
    Struct_800F5B18(const Struct_80026CAC& h);
    virtual ~Struct_800F5B18();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    // Finds the rope and the walker, and ties itself to them
    virtual void fn_vt0C();
    // 0x800F6138
    virtual unsigned int fn_vt44() { return 0x3B; }

    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ int unk84;
    /* 0x88 */ Struct_8009A2A8 unk88;
    /* 0x8C */ Struct_8009A2A8 unk8C;
    /* 0x90 */ bool unk90;
    /* 0x94 */ Struct_8009A2A8 unk94;
    /* 0x98 */ Struct_80026CAC unk98;
    /* 0x9C */ Struct_80026CAC unk9C;
};

#endif
