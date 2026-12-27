#ifndef ENGINE_UNK_80026928_H
#define ENGINE_UNK_80026928_H

#include "engine/objects/unk_80021BB0.h"

// What an object of type 8 is made from
struct Struct_800269E0 : public Struct_80022270 {
    // Its part's data
    /* 0x60 */ Struct_80024768* unk60;
    // A name (it isn't made without one)
    /* 0x64 */ const char* unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
};

// An object of type 8 (its part, the cut scene player, is made by unk_80054EDC.cpp)
class Struct_80026928 : public Struct_80021F3C {
public:
    Struct_80026928(const Struct_80026CAC& h, int type);
    virtual ~Struct_80026928();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80026ACC
    virtual unsigned int fn_vt44() { return 8; }

    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ const char* unk78;
};

#endif
