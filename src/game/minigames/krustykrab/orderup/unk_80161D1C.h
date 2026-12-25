#ifndef GAME_UNK_80161D1C_H
#define GAME_UNK_80161D1C_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"

// Order Up: The waiter's object, type 0x4C (unk_80161D1C.cpp). The names are made up.

// The object of type 0x4C (with the part of the objects it's a base of, unk_80165F14.cpp)
class Struct_80161D1C : public Struct_800B73C8 {
public:
    Struct_80161D1C(const Struct_80026CAC& h);
    virtual ~Struct_80161D1C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
