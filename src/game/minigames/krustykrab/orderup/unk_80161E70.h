#ifndef GAME_UNK_80161E70_H
#define GAME_UNK_80161E70_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"

// Order Up: The kitchen hand's object, type 0x46 (unk_80161E70.cpp). The names are made up.

// The kitchen hand's object (type 0x46)
class Struct_80161E70 : public Struct_800B73C8 {
public:
    Struct_80161E70(const Struct_80026CAC& h);
    virtual ~Struct_80161E70();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
