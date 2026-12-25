#ifndef GAME_UNK_8016B314_H
#define GAME_UNK_8016B314_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Machine Meltdown: The object of type 0x4F (unk_8016B314.cpp), which has the machines' manager
// (unk_8016A718.h) as its part. The names are made up.

// The object of type 0x4F: it has the machines' manager as its part
class Struct_8016B314 : public Struct_80027A14 {
public:
    Struct_8016B314(const Struct_80026CAC& h);
    virtual ~Struct_8016B314();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // Its type
    virtual unsigned int fn_vt44();
};

#endif
