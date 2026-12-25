#ifndef ENGINE_UNK_80027490_H
#define ENGINE_UNK_80027490_H

#include "engine/objects/unk_8002780C.h"

// What a light is made from
struct Struct_800275F0 : public Struct_800278BC {
    // Which kind (directional, ambient or point)
    int unk6C;
    // Its colour, and its radius
    unsigned char unk70;
    unsigned char unk71;
    unsigned char unk72;
    unsigned char unk73;
    int unk74;
    float unk78;
};

// A light (type 5)
class Struct_80027490 : public Struct_8002780C {
public:
    Struct_80027490(const Struct_80026CAC& h, int type);
    virtual ~Struct_80027490();
    virtual void fn_vt20();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44() { return 5; }
    virtual void fn_vt48();
    // Sets its radius and its colour
    void fn_80027780(float radius);
    void fn_800277B0(const RwRGBAReal* color);

    float unk70;
    RpLight* unk74;
    // Its slot in the lights (0xFF for none)
    unsigned char unk78;
    Struct_80009A94<void*> unk7C;
};

#endif
