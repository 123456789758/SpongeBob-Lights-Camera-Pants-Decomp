#ifndef GAME_UNK_80126AE0_H
#define GAME_UNK_80126AE0_H

#include "game/objects/unk_80127590.h"

// Tethered & Weathered: The object of type 0x41 (unk_80126AE0.cpp): like type 0x40's, with the wind
// meter's blend (unk_801257B8.cpp) as its mode part. Placeholder names throughout.

// The object of type 0x41: the same, with the blend the manager's wind moves instead (made by
// fn_801268A0 in unk_801257B8)
class Struct_80126AE0 : public Struct_80127590 {
public:
    Struct_80126AE0(const Struct_80026CAC& h, int type);
    virtual ~Struct_80126AE0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80126BD8
    // Its type
    virtual unsigned int fn_vt44() { return 0x41; }
};

#endif
