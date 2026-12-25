#ifndef GAME_UNK_8015C41C_H
#define GAME_UNK_8015C41C_H

#include "engine/objects/unk_80021BB0.h"
#include "game/objects/unk_80127590.h"

// Machine Meltdown: The machine object (type 0x47: it has the machine part of unk_8015B4D4.cpp,
// unk_8015C41C.cpp). The names are made up.

// An object with a machine part (type 0x47)
class Struct_8015C41C : public Struct_80127590 {
public:
    Struct_8015C41C(const Struct_80026CAC& h, int type);
    virtual ~Struct_8015C41C();
    // Sets it up from its data: makes the machine part
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual unsigned int fn_vt44();
};

#endif
