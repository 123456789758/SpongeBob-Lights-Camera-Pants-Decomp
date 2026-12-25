#ifndef GAME_UNK_802489C0_H
#define GAME_UNK_802489C0_H

#include "game/players/unk_800B608C.h"

// Jellyfish Swish: The player object (unk_802489C0.cpp): the object of type 0x7C. The names are
// made up.

// The object of type 0x7C: a player of the Yoink mini-game
class Struct_802489C0 : public Struct_800B73C8 {
public:
    Struct_802489C0(const Struct_80026CAC& h);
    virtual ~Struct_802489C0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual unsigned int fn_vt44();
};

#endif
