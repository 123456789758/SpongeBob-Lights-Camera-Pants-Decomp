#ifndef GAME_UNK_802B69A8_H
#define GAME_UNK_802B69A8_H

#include "engine/objects/unk_80027A14.h"

// Charge!: The turntable's object (type 0x8F, unk_802B69A8.cpp). The names are made up.

// The turntable's object (type 0x8F)
class Struct_802B69A8 : public Struct_80027A14 {
public:
    Struct_802B69A8(const Struct_80026CAC& h);
    virtual ~Struct_802B69A8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x802B6AE4
    virtual unsigned int fn_vt44() { return 0x8F; }
};

#endif
