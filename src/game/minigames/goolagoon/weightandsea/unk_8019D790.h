#ifndef GAME_UNK_8019D790_H
#define GAME_UNK_8019D790_H

#include "game/players/unk_800B608C.h"

// Weight & Sea: The player's object (unk_8019D790.cpp). Placeholder names throughout.

// The player's object (type 0x5D)
class Struct_8019D790 : public Struct_800B73C8 {
public:
    Struct_8019D790(const Struct_80026CAC& h);
    virtual ~Struct_8019D790();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x8019D8CC
    virtual unsigned int fn_vt44() { return 0x5D; }
};

#endif
