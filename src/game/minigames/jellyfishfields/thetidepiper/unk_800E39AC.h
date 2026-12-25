#ifndef GAME_UNK_800E39AC_H
#define GAME_UNK_800E39AC_H

#include "game/players/unk_800B608C.h"

// The Tide Piper: The jellyfish catcher's object type (unk_800E39AC.cpp): the object the catcher's
// part (unk_800E3B00.cpp) goes with. Placeholder names throughout.

// An object of the catcher's type (type 0x33)
class Struct_800E39AC : public Struct_800B73C8 {
public:
    Struct_800E39AC(const Struct_80026CAC& h);
    virtual ~Struct_800E39AC();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
