#ifndef GAME_UNK_80175A30_H
#define GAME_UNK_80175A30_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"

// Order Up: The customer's object type (type 0x50, unk_80175A30.cpp). Placeholder names throughout.

// The customer's object type (type 0x50): its mode part is the customer's behaviour part
class Struct_80175A30 : public Struct_800B73C8 {
public:
    Struct_80175A30(const Struct_80026CAC& h);
    virtual ~Struct_80175A30();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
