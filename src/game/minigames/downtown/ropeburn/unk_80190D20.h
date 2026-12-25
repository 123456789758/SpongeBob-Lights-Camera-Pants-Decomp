#ifndef GAME_UNK_80190D20_H
#define GAME_UNK_80190D20_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"

// Rope Burn: The climber object, type 0x57 (unk_80190D20.cpp). Placeholder names throughout.

// The climber object (object type 0x57)
class Struct_80190D20 : public Struct_800B73C8 {
public:
    Struct_80190D20(const Struct_80026CAC& h);
    virtual ~Struct_80190D20();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80190E5C
    virtual unsigned int fn_vt44() { return 0x57; }
};

#endif
