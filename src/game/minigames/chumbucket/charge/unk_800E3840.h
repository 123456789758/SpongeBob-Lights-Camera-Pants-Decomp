#ifndef GAME_UNK_800E3840_H
#define GAME_UNK_800E3840_H

#include "game/players/unk_800B608C.h"

// Charge!: The charger's object type (unk_800E3840.cpp): the object the charger's part
// (unk_800DF5FC.cpp) goes with. Placeholder names throughout.

// An object of the charger's type (type 0x30)
class Struct_800E3840 : public Struct_800B73C8 {
public:
    Struct_800E3840(const Struct_80026CAC& h);
    virtual ~Struct_800E3840();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
