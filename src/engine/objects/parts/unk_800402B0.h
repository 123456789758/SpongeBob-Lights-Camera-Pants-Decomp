#ifndef ENGINE_UNK_800402B0_H
#define ENGINE_UNK_800402B0_H

#include "engine/objects/parts/unk_80039F30.h"

// An object's movement part that follows a path (unk_8004038C.cpp). Placeholder names throughout.

class Struct_80027BDC;

// The part moving an object along a path (kind 4): it runs along it (bouncing back at the ends of
// an open one), or goes to a place on it when the scripts say so, speeding up and slowing down
class Struct_80040560 : public Struct_80031DC8 {
public:
    Struct_80040560();
    // 0x80041F20
    virtual ~Struct_80040560() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    // 0x80041EF0
    virtual int fn_vt4C() { return 4; }
    // Gives it to an object (keeping the object's scale)
    virtual void fn_vt10(Struct_80021F3C* o);
    // 0x80041EB8
    // Sets the path's name
    virtual void fn_vt84(const char* name) {
        unk80 = name;
        unk84.unk0 = 0;
    }
    // 0x80041EF8
    // Its speed
    virtual float fn_vt88() { return unkBC; }
    // 0x80041EA0
    virtual void fn_vt8C(float speed) { unkBC = speed; }
    // 0x80041F00
    // Whether it's going somewhere (rather than running along)
    virtual bool fn_vt90() { return unkB0; }
    // 0x80041EA8
    virtual void fn_vt94(bool b) { unkB0 = b; }
    // 0x80041F08
    // Where it is, and where it's going
    virtual float fn_vt98() { return unkB4; }
    // 0x80041EB0
    virtual void fn_vt9C(float t) { unkB4 = t; }
    // 0x80041F10
    virtual float fn_vtA0() { return unkB8; }
    // 0x80041F18
    virtual void fn_vtA4(float t) { unkB8 = t; }
    // 0x80041E98
    // How long it waits at the ends, how much it eases, whether it turns with the path, and its
    // turn on the path (radians)
    virtual void fn_vtA8(float time) { unk8C = time; }
    // 0x80041E90
    virtual void fn_vtAC(float ease) { unk88 = ease; }
    // 0x80041E88
    virtual void fn_vtB0(bool b) { unk94 = b; }
    // 0x80041E6C
    virtual void fn_vtB4(const RwV3d* angles) { unk98 = *angles; }

    // The path (looked up by name the first time)
    Struct_80027BDC* fn_800406E8();

    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ Struct_80026CAC unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    // How long it still waits
    /* 0x90 */ float unk90;
    /* 0x94 */ bool unk94;
    /* 0x98 */ RwV3d unk98;
    // The object's scale
    /* 0xA4 */ Struct_80007C74 unkA4;
    /* 0xB0 */ bool unkB0;
    // Whether it's signalled it's done
    /* 0xB1 */ bool unkB1;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    // Its top speed, acceleration and deceleration, and its speed
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
};

#endif
