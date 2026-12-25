#ifndef GAME_UNK_8019D5F8_H
#define GAME_UNK_8019D5F8_H

#include "engine/objects/unk_80021BB0.h"

// Weight & Sea: The weight station's object (unk_8019D5F8.cpp). Placeholder names throughout.

// The weight station's object (type 0x5F)
class Struct_8019D5F8 : public Struct_80021F3C {
public:
    Struct_8019D5F8(const Struct_80026CAC& h);
    virtual ~Struct_8019D5F8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x8019D778
    virtual unsigned int fn_vt44() { return 0x5F; }
};

#endif
