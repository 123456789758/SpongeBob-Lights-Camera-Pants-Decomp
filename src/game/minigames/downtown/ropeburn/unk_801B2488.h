#ifndef GAME_UNK_801B2488_H
#define GAME_UNK_801B2488_H

#include "game/players/unk_800B608C.h"

// Rope Burn: The battery carrier's player object (type 0x58), of the winch puzzle
// (unk_801B2488.cpp). Placeholder names throughout.

// The player object
class Struct_801B2488 : public Struct_800B73C8 {
public:
    Struct_801B2488(const Struct_80026CAC& h);
    virtual ~Struct_801B2488();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
