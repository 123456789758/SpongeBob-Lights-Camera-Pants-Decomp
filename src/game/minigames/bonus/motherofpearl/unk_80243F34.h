#ifndef GAME_UNK_80243F34_H
#define GAME_UNK_80243F34_H

#include "game/players/unk_800B608C.h"

// Mother of Pearl: The player object (unk_80243F34.cpp): the object of type 0x7E, whose mode part
// is in unk_80244088.cpp. The names are made up.

// The object of type 0x7E
class Struct_80243F34 : public Struct_800B73C8 {
public:
    Struct_80243F34(const Struct_80026CAC& h);
    virtual ~Struct_80243F34();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
