#ifndef GAME_UNK_801D1B5C_H
#define GAME_UNK_801D1B5C_H

#include "engine/objects/unk_80021BB0.h"

// Pedal of Honor: The object with ramps (unk_801D1B5C.cpp). The names are made up.

// An object with ramps (type 99)
class Struct_801D1B5C : public Struct_80021F3C {
public:
    Struct_801D1B5C(const Struct_80026CAC& h);
    virtual ~Struct_801D1B5C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x801D1CDC
    virtual unsigned int fn_vt44() {
        return 99;
    }
};

#endif
