#ifndef GAME_UNK_80201508_H
#define GAME_UNK_80201508_H

#include "game/players/unk_800B608C.h"

// Floor It: The car race's player object (type 0x69, unk_80201508.cpp). The names are made up.

// A car's player object (type 0x69)
class Struct_80201508 : public Struct_800B73C8 {
public:
    Struct_80201508(const Struct_80026CAC& h);
    virtual ~Struct_80201508();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80201604
    virtual unsigned int fn_vt44() { return 0x69; }
};

#endif
