#ifndef GAME_UNK_802263E0_H
#define GAME_UNK_802263E0_H

#include "game/players/unk_800B608C.h"

// Breakin' Out: The players (unk_802263E0.cpp): the object, which keeps a mode part made from its
// data. The names are made up.

class Struct_802384A8;

// A player of the minigame (type 0x71)
class Struct_802263E0 : public Struct_800B73C8 {
public:
    Struct_802263E0(const Struct_80026CAC& h);
    virtual ~Struct_802263E0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt28();
    // Its mode part
    Struct_802384A8* fn_80226554();
    // 0x8022655C
    // Its type
    virtual unsigned int fn_vt44() { return 0x71; }
};

#endif
