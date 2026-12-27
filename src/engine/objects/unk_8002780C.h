#ifndef ENGINE_UNK_8002780C_H
#define ENGINE_UNK_8002780C_H

#include "engine/objects/unk_80021BB0.h"

// What the objects below are made from
struct Struct_800278BC : public Struct_80022270 {
    // Its parts' data
    /* 0x60 */ Struct_80024768* unk60;
    /* 0x64 */ Struct_80024768* unk64;
    /* 0x68 */ void* unk68;
};

// An object with parts made from its data (type 1)
class Struct_8002780C : public Struct_80021F3C {
public:
    Struct_8002780C(const Struct_80026CAC& h, int type);
    virtual ~Struct_8002780C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80027A04
    virtual unsigned int fn_vt44() { return 1; }
};

#endif
