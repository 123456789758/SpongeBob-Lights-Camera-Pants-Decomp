#ifndef GAME_UNK_802539AC_H
#define GAME_UNK_802539AC_H

#include "game/players/unk_800B608C.h"

// Jig on the Brig: The object type that makes a dancer's part (unk_802539AC.cpp; the part is
// unk_802578C4.cpp's). The names are made up.

// The object type that makes a dancer's part (type 0x80)
class Struct_802539AC : public Struct_800B73C8 {
public:
    Struct_802539AC(const Struct_80026CAC& h);
    virtual ~Struct_802539AC();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
