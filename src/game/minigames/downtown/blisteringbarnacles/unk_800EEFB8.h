#ifndef GAME_UNK_800EEFB8_H
#define GAME_UNK_800EEFB8_H

#include "engine/objects/unk_80027A14.h"

// Blistering Barnacles: The apparatus's object (unk_800EEFB8.cpp): the object of type 0x34 the
// apparatus is made as. Placeholder names throughout.

class Struct_8005DF84;

// The apparatus's object (type 0x34): it gets the apparatus as its part (unk_800E979C.cpp)
class Struct_800EEFB8 : public Struct_80027A14 {
public:
    Struct_800EEFB8(const Struct_80026CAC& h);
    virtual ~Struct_800EEFB8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x800EF10C
    virtual unsigned int fn_vt44() { return 0x34; }
};

#endif
