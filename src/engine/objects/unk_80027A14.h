#ifndef ENGINE_UNK_80027A14_H
#define ENGINE_UNK_80027A14_H

#include "engine/objects/unk_8002780C.h"

// What the objects of type 2 are made from
struct Struct_80027AC4 : public Struct_800278BC {
    /* 0x6C */ Struct_80024768* unk6C;
    /* 0x70 */ void* unk70;
    /* 0x74 */ void* unk74;
};

// An object with more parts (type 2)
class Struct_80027A14 : public Struct_8002780C {
public:
    Struct_80027A14(const Struct_80026CAC& h, int type);
    virtual ~Struct_80027A14();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80027BCC
    virtual unsigned int fn_vt44() { return 2; }
};

#endif
