#ifndef GAME_UNK_80127590_H
#define GAME_UNK_80127590_H

#include "engine/objects/unk_80027A14.h"

// The object of type 0x40 (unk_80127590.cpp): an object with more parts that has the three-way
// animation blend (unk_80126BF0.cpp) as its mode part. Placeholder names throughout.

// The object of type 0x40: an object with more parts that has the blend as its mode part
class Struct_80127590 : public Struct_80027A14 {
public:
    Struct_80127590(const Struct_80026CAC& h, int type);
    virtual ~Struct_80127590();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x8012772C
    // Its type
    virtual unsigned int fn_vt44() { return 0x40; }
};

#endif
