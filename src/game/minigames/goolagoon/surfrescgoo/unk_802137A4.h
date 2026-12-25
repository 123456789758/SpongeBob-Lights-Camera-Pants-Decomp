#ifndef GAME_UNK_802137A4_H
#define GAME_UNK_802137A4_H

#include "game/players/unk_800B608C.h"

// Surf Resc-Goo: The fisher object (unk_802137A4.cpp). The names are made up.

// The fisher's object
class Struct_802137A4 : public Struct_800B73C8 {
public:
    Struct_802137A4(const Struct_80026CAC& h);
    virtual ~Struct_802137A4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
