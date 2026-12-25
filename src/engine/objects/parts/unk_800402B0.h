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
    virtual ~Struct_80040560() {}
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    virtual int fn_vt4C() { return 4; }
    // Gives it to an object (keeping the object's scale)
    virtual void fn_vt10(Struct_80021F3C* o);
    // Sets the path's name
    virtual void fn_vt84(const char* name) {
        unk80 = name;
        unk84.unk0 = 0;
    }
    // Its speed
    virtual float fn_vt88() { return unkBC; }
    virtual void fn_vt8C(float speed) { unkBC = speed; }
    // Whether it's going somewhere (rather than running along)
    virtual bool fn_vt90() { return unkB0; }
    virtual void fn_vt94(bool b) { unkB0 = b; }
    // Where it is, and where it's going
    virtual float fn_vt98() { return unkB4; }
    virtual void fn_vt9C(float t) { unkB4 = t; }
    virtual float fn_vtA0() { return unkB8; }
    virtual void fn_vtA4(float t) { unkB8 = t; }
    // How long it waits at the ends, how much it eases, whether it turns with the path, and its
    // turn on the path (radians)
    virtual void fn_vtA8(float time) { unk8C = time; }
    virtual void fn_vtAC(float ease) { unk88 = ease; }
    virtual void fn_vtB0(bool b) { unk94 = b; }
    virtual void fn_vtB4(const RwV3d* angles) { unk98 = *angles; }

    // The path (looked up by name the first time)
    Struct_80027BDC* fn_800406E8();

    Struct_8009A2A8 unk80;
    Struct_80026CAC unk84;
    float unk88;
    float unk8C;
    // How long it still waits
    float unk90;
    bool unk94;
    RwV3d unk98;
    // The object's scale
    RwV3d unkA4;
    bool unkB0;
    // Whether it's signalled it's done
    bool unkB1;
    float unkB4;
    float unkB8;
    // Its top speed, acceleration and deceleration, and its speed
    float unkBC;
    float unkC0;
    float unkC4;
    float unkC8;
};

#endif
