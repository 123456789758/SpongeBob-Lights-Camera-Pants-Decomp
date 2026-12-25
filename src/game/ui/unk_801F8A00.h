#ifndef GAME_UNK_801F8A00_H
#define GAME_UNK_801F8A00_H

#include "game/ui/unk_801E47AC.h"

// The base of the modules that show screens (unk_801F8A00.cpp). The names are made up.

// A module showing screens: the resources it takes, and what takes them
class Struct_801F8A00 : public Struct_8002A6E8 {
public:
    Struct_801F8A00();
    virtual ~Struct_801F8A00();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt18();

    /* 0x18 */ Struct_8006477C unk18;
    /* 0x54 */ Struct_8006477C_Desc unk54;
    /* 0x60 */ Struct_8006440C unk60;
};

#endif
