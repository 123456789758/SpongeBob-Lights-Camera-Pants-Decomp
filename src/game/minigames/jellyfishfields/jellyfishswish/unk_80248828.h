#ifndef GAME_UNK_80248828_H
#define GAME_UNK_80248828_H

#include "engine/objects/unk_80021BB0.h"

// Jellyfish Swish: The jellyfish manager (unk_80248828.cpp): the object of type 0x7D, whose mode
// part is in unk_80248AE4.cpp. The names are made up.

// The object of type 0x7D: the jellyfish manager
class Struct_80248828 : public Struct_80021F3C {
public:
    Struct_80248828(const Struct_80026CAC& h);
    virtual ~Struct_80248828();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
