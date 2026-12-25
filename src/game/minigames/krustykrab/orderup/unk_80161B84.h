#ifndef GAME_UNK_80161B84_H
#define GAME_UNK_80161B84_H

#include "engine/objects/unk_80021BB0.h"

// Order Up: The object of type 0x4D, with the food manager (unk_80161B84.cpp). The names are made
// up.

// The object of type 0x4D, with the food manager
class Struct_80161B84 : public Struct_80021F3C {
public:
    Struct_80161B84(const Struct_80026CAC& h);
    virtual ~Struct_80161B84();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
