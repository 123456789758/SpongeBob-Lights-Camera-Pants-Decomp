#ifndef ENGINE_UNK_80028C00_H
#define ENGINE_UNK_80028C00_H

#include "engine/objects/unk_80021BB0.h"

// What a trigger is made from: its shape (0 a box, 1 a sphere), what it collides with, and its
// parts' data
struct Struct_80028D08 : public Struct_80022270 {
    /* 0x60 */ int unk60;
    /* 0x64 */ int unk64;
    /* 0x68 */ Struct_80024768* unk68;
    /* 0x6C */ Struct_80024768* unk6C;
};

// A trigger (an object of type 4): calls its script's OnTriggerEnter and OnTriggerLeave as objects
// come into its collision trigger and leave it
class Struct_80028C58 : public Struct_80021F3C {
public:
    Struct_80028C58(const Struct_80026CAC& h, int type);
    virtual ~Struct_80028C58();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80029540
    virtual unsigned int fn_vt44() { return 4; }
};

#endif
