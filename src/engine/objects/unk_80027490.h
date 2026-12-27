#ifndef ENGINE_UNK_80027490_H
#define ENGINE_UNK_80027490_H

#include "engine/objects/unk_8002780C.h"

// What a light is made from
struct Struct_800275F0 : public Struct_800278BC {
    // Which kind (directional, ambient or point)
    /* 0x6C */ int unk6C;
    // Its colour, and its radius
    /* 0x70 */ unsigned char unk70;
    /* 0x71 */ unsigned char unk71;
    /* 0x72 */ unsigned char unk72;
    /* 0x73 */ unsigned char unk73;
    /* 0x74 */ int unk74;
    /* 0x78 */ float unk78;
};

// A light (type 5)
class Struct_80027490 : public Struct_8002780C {
public:
    Struct_80027490(const Struct_80026CAC& h, int type);
    virtual ~Struct_80027490();
    virtual void fn_vt20();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x800277F4
    virtual unsigned int fn_vt44() { return 5; }
    virtual void fn_vt48();
    // Sets its radius and its colour
    void fn_80027780(float radius);
    void fn_800277B0(const RwRGBAReal* color);

    /* 0x70 */ float unk70;
    /* 0x74 */ RpLight* unk74;
    // Its slot in the lights (0xFF for none)
    /* 0x78 */ unsigned char unk78;
    /* 0x7C */ Struct_80009A94<void*> unk7C;
};

#endif
