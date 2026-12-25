#ifndef GAME_UNK_802B08FC_H
#define GAME_UNK_802B08FC_H

#include "engine/objects/unk_80027A14.h"

// The mini map's object (unk_802B08FC.cpp). The names are made up.

// The object with a mini map
class Struct_802B08FC : public Struct_80027A14 {
public:
    Struct_802B08FC(const Struct_80026CAC& h);
    virtual ~Struct_802B08FC();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
