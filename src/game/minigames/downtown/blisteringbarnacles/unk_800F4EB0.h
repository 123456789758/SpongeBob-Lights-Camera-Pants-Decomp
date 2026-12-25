#ifndef GAME_UNK_800F4EB0_H
#define GAME_UNK_800F4EB0_H

#include "game/players/unk_800B608C.h"

// Blistering Barnacles: The player's object (unk_800F4EB0.cpp): the object of type 0x35 the player
// is made as. Placeholder names throughout.

// The Blistering Barnacles player: the object of type 0x35 that gets the part that runs the
// player's character
class Struct_800F4EB0 : public Struct_800B73C8 {
public:
    Struct_800F4EB0(const Struct_80026CAC& h);
    virtual ~Struct_800F4EB0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x800F4FEC
    virtual unsigned int fn_vt44() { return 0x35; }
};

#endif
