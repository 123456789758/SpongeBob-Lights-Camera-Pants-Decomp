#ifndef GAME_UNK_80138BB8_H
#define GAME_UNK_80138BB8_H

#include "engine/objects/unk_80021BB0.h"

// Surface Tension: The objects of type 0x2F (unk_80138BB8.cpp): they get the manager's part (made
// by unk_80127890.cpp). Placeholder names throughout.

// What the objects of type 0x2F are made from: the data of their collision part
struct Struct_80138C68_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;
};

class Struct_80138BB8 : public Struct_80021F3C {
public:
    Struct_80138BB8(const Struct_80026CAC& h);
    virtual ~Struct_80138BB8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80138D38
    // Its type
    virtual unsigned int fn_vt44() { return 0x2F; }
};

#endif
