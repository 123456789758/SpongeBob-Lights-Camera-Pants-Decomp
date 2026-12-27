#ifndef ENGINE_UNK_80031DC8_H
#define ENGINE_UNK_80031DC8_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/math/unk_80096AA4.h"

// The movement parts' base (unk_80031DC8.cpp): what every object's movement part is. Placeholder
// names throughout.

struct Struct_80031F20;

// How a part's data says it's updated (the rooms it's updated in, and how often)
struct Struct_8003272C {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ bool unk8;
};

// The part's rotation and position, which are copied member by member
struct Struct_80031DC8_Quat : public RtQuat {
    Struct_80031DC8_Quat() {}
    Struct_80031DC8_Quat(const Struct_80031DC8_Quat& q) {
        imag.x = q.imag.x;
        imag.y = q.imag.y;
        imag.z = q.imag.z;
        real = q.real;
    }
};
struct Struct_80031DC8_Pos : public RwV3d {
    Struct_80031DC8_Pos() {}
    Struct_80031DC8_Pos(const Struct_80031DC8_Pos& v) {
        x = v.x;
        y = v.y;
        z = v.z;
    }
    Struct_80031DC8_Pos& operator=(const RwV3d& v) {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
};

// An object's movement part (each kind made by its own unit). It keeps where the object is, flags
// the scripts set, and the jitter shaking the object's model; the scripts see it by its handle.
class Struct_80031DC8 : public Struct_8002CE84, public Struct_8006C9A0 {
public:
    Struct_80031DC8();
    // 0x80032F0C
    virtual ~Struct_80031DC8() {}
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();
    // 0x80032F8C
    // Its kind
    virtual int fn_vt4C() { return 0; }
    // 0x80032F94
    // Its flags
    virtual int fn_vt50() { return unk38; }
    // 0x80032F9C
    virtual void fn_vt54(unsigned int f) { unk38 = f; }
    // 0x80032FA4
    virtual void fn_vt58(unsigned int f) { unk38 &= ~f; }
    // 0x80032FB4
    virtual bool fn_vt5C(unsigned int f) { return (unk38 & f) == f; }
    // 0x80032FCC
    virtual unsigned int fn_vt60() { return unk3C; }
    // 0x80032FD4
    virtual void fn_vt64(unsigned int f) { unk3C = f; }
    // 0x80032FDC
    virtual void fn_vt68(unsigned int f) { unk3C |= f; }
    // 0x80032FEC
    virtual void fn_vt6C(unsigned int f) { unk3C &= ~f; }
    // 0x80032FFC
    virtual bool fn_vt70(unsigned int f) { return (unk3C & f) == f; }
    // 0x80033014
    // Its rotation and position
    virtual Struct_80031DC8_Quat fn_vt74() { return unk40; }
    // 0x80033038
    virtual Struct_80031DC8_Pos fn_vt78() { return unk50; }
    // Sets how it's updated
    virtual void fn_vt7C(Struct_8003272C* x);

    /* 0x38 */ unsigned int unk38;
    /* 0x3C */ unsigned int unk3C;
    /* 0x40 */ Struct_80031DC8_Quat unk40;
    /* 0x50 */ Struct_80031DC8_Pos unk50;
    // The root movement and turn its animation last gave it
    /* 0x5C */ RwV3d unk5C;
    /* 0x68 */ RtQuat unk68;
    // Its jitter (0 when it isn't shaking)
    /* 0x78 */ Struct_80031F20* unk78;
    /* 0x7C */ bool unk7C;
    /* 0x7D */ bool unk7D;
};

// Whether o has a movement part of the given kind (any if 0)
bool fn_80032788(Struct_80021F3C* o, int kind);

#endif
