#ifndef GAME_UNK_80125664_H
#define GAME_UNK_80125664_H

#include "game/players/unk_800B608C.h"

// Machine Meltdown: The repairing player's object (unk_80125664.cpp): a player object of type 0x3F
// whose mode part is the one in unk_80120D98.cpp. Placeholder names throughout.

// The object of type 0x3F: a player object whose mode part is the repairing player's (made by
// fn_80120E1C in unk_80120D98)
class Struct_80125664 : public Struct_800B73C8 {
public:
    Struct_80125664(const Struct_80026CAC& h);
    virtual ~Struct_80125664();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x801257A0
    // Its type
    virtual unsigned int fn_vt44() { return 0x3F; }
};

#endif
