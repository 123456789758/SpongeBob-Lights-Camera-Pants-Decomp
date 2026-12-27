#ifndef ENGINE_UNK_8003CA18_H
#define ENGINE_UNK_8003CA18_H

#include "engine/objects/parts/unk_80039F30.h"

// An object's physical movement part (unk_8003CB24.cpp). Placeholder names throughout.

// The part moving an object physically (kind 1): it spins it, moves it with a velocity (blending
// into new ones), speeds it up, bounces it off what it hits, and turns it to a rotation or to look
// at a point over time
class Struct_8003D0B4 : public Struct_80031DC8 {
public:
    Struct_8003D0B4() {
        unk105 = false;
        unk108 = false;
        unk109 = false;
        unkD0.x = unkD0.y = unkD0.z = 0.0f;
        unkDC.x = unkDC.y = unkDC.z = 0.0f;
        unkE8 = 0.0f;
        unkEC = 0.0f;
        unk104 = false;
        unkF0.x = unkF0.y = unkF0.z = 0.0f;
        unk106 = false;
        unkFC = 0.1f;
        unk107 = false;
        unk100 = 1.0f;
    }
    // 0x800402DC
    virtual ~Struct_8003D0B4() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    // 0x800402B0
    virtual int fn_vt4C() { return 1; }
    // 0x800402B8
    // Its spin
    virtual Struct_80007C74 fn_vt80() { return unk80; }
    // Spins it (degrees a second), blending in over time
    virtual void fn_vt84(float time, const Struct_80007C74* spin);
    // Turns it to a rotation (degrees) over time
    virtual void fn_vt88(float time, float ease, const Struct_80007C74* angles);
    // 0x800402D4
    // Its velocity
    virtual const Struct_80007C74* fn_vt8C() { return &unkD0; }
    // Sets its velocity, blending in over time
    virtual void fn_vt90(float time, const Struct_80007C74* v);
    // Adds to its velocity
    virtual void fn_vt94(const Struct_80007C74* v);
    // Sets its acceleration
    virtual void fn_vt98(const Struct_80007C74* a);
    // Sets how it bounces
    virtual void fn_vt9C(float bounce, bool on);
    // Turns it to look at a point over time (pitch kept between min and max)
    virtual void fn_vtA0(float time, float ease, float minPitch, float maxPitch, const Struct_80007C74* target);

    // Throws it at a point, to land there after time
    void fn_8003D610(float time, const Struct_80007C74* target);

    // Its spin (radians a second), the one it's blending from, and how long that takes
    /* 0x80 */ Struct_80007C74 unk80;
    /* 0x8C */ Struct_80007C74 unk8C;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    // How long since it was straightened up
    /* 0xA0 */ float unkA0;
    // The rotation it's turning from and to, how far through, how long, and how it eases
    /* 0xA4 */ RtQuat unkA4;
    /* 0xB4 */ RtQuat unkB4;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    // Its velocity, the one it's blending from, and how long that takes
    /* 0xD0 */ Struct_80007C74 unkD0;
    /* 0xDC */ Struct_80007C74 unkDC;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    // Its acceleration
    /* 0xF0 */ Struct_80007C74 unkF0;
    // How much a bounce takes off, and the speed lost
    /* 0xFC */ float unkFC;
    /* 0x100 */ float unk100;
    // Whether it's moving, spinning, speeding up and bouncing, and turning to look at a point or
    // to a rotation
    /* 0x104 */ bool unk104;
    /* 0x105 */ bool unk105;
    /* 0x106 */ bool unk106;
    /* 0x107 */ bool unk107;
    /* 0x108 */ bool unk108;
    /* 0x109 */ bool unk109;
};

// A quaternion from angles about x, y and z
void fn_8004006C(float x, float y, float z, RtQuat* q);
// Registers the scripts' functions for it
void fn_80040040(gmMachine* a_machine, int a_type);

#endif
