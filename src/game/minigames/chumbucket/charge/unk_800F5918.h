#ifndef GAME_UNK_800F5918_H
#define GAME_UNK_800F5918_H

#include "engine/objects/unk_8002780C.h"

// Charge!: The lightning's object (unk_800F5918.cpp): the object of type 0x37 that holds the
// lightning (its part is in unk_800F5004.cpp). Placeholder names throughout.

// The lightning's object: it keeps the name of the animation its blender plays
class Struct_800F5918 : public Struct_8002780C {
public:
    Struct_800F5918(const Struct_80026CAC& h, int type);
    virtual ~Struct_800F5918();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x800F5B00
    virtual unsigned int fn_vt44() { return 0x37; }

    // Starts the animation it keeps the name of
    void fn_800F5AC8();

    /* 0x70 */ const char* unk70;
};

#endif
