#ifndef GAME_UNK_8029A67C_H
#define GAME_UNK_8029A67C_H

#include "game/players/unk_800B608C.h"

// Seahorse Stampede: The player object (unk_8029A67C.cpp), whose mode part is in unk_802A07D8.cpp.
// The names are made up.

// The players' object type
class Struct_8029A67C : public Struct_800B73C8 {
public:
    Struct_8029A67C(const Struct_80026CAC& h);
    virtual ~Struct_8029A67C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
