#ifndef GAME_UNK_802A6E24_H
#define GAME_UNK_802A6E24_H

#include "engine/objects/unk_80027A14.h"

// The credits screen's object (unk_802A6E24.cpp). Names are made up.

// The object that shows the credits (object type 0x8B)
class Struct_802A6E24 : public Struct_80027A14 {
public:
    Struct_802A6E24(const Struct_80026CAC& h);
    virtual ~Struct_802A6E24();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
