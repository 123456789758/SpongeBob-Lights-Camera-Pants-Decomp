#ifndef GAME_UNK_801B88D0_H
#define GAME_UNK_801B88D0_H

#include "engine/objects/unk_80027A14.h"

class Struct_801BCA70;

// Inflatable Pants: The manager object (type 0x60, unk_801B88D0.cpp). Placeholder names throughout.

// The manager object
class Struct_801B88D0 : public Struct_80027A14 {
public:
    Struct_801B88D0(const Struct_80026CAC& h);
    virtual ~Struct_801B88D0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x801B8A14
    virtual unsigned int fn_vt44() {
        return 0x60;
    }
    // Its mode part (the minigame)
    Struct_801BCA70* fn_801B8A0C() const;
};

#endif
