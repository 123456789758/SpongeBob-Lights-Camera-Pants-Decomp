#ifndef GAME_UNK_802101E0_H
#define GAME_UNK_802101E0_H

#include "engine/objects/unk_80021BB0.h"

// Floor It: The race director's object (unk_802101E0.cpp). The names are made up.

// The race director's object
class Struct_802101E0 : public Struct_80021F3C {
public:
    Struct_802101E0(const Struct_80026CAC& h);
    virtual ~Struct_802101E0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
