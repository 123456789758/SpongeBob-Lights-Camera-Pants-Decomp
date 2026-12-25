#ifndef GAME_UNK_801D1CF4_H
#define GAME_UNK_801D1CF4_H

#include "game/players/unk_800B608C.h"

// Pedal of Honor: The player object (type 98, unk_801D1CF4.cpp). The names are made up.

// The minigame's player (type 98)
class Struct_801D1CF4 : public Struct_800B73C8 {
public:
    Struct_801D1CF4(const Struct_80026CAC& h);
    virtual ~Struct_801D1CF4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x801D1E30
    virtual unsigned int fn_vt44() {
        return 0x62;
    }
};

#endif
