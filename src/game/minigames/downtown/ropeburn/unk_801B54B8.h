#ifndef GAME_UNK_801B54B8_H
#define GAME_UNK_801B54B8_H

#include "engine/objects/unk_80027A14.h"

// Rope Burn: The winch puzzle's manager object (type 0x5A, unk_801B54B8.cpp). Placeholder names
// throughout.

// The manager object
class Struct_801B54B8 : public Struct_80027A14 {
public:
    Struct_801B54B8(const Struct_80026CAC& h);
    virtual ~Struct_801B54B8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
