#ifndef ENGINE_UNK_8004273C_H
#define ENGINE_UNK_8004273C_H

#include "engine/objects/parts/unk_8011B778.h"

// The part drawing an object's model (unk_8004273C.cpp). Placeholder names throughout.

class gmMachine;
struct RpHAnimHierarchy;

// The part drawing an object's model (type 2), animated if the model has bones (starting an
// animation once it's loaded), and keeping its bounding sphere where the object is
class Struct_800427D4 : public Struct_8011B778 {
public:
    Struct_800427D4(Struct_80021F3C* o);
    virtual ~Struct_800427D4() {}
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual int fn_vt40() { return 2; }
    virtual bool fn_vt48(Struct_80042090_Sphere* s);
    virtual bool fn_vt54(void* data);
    virtual void fn_vt64();

    // Sets it up for o from data
    bool fn_80042848(Struct_80021F3C* o, Struct_80024768* data);
    // Starts its animation
    void fn_80042E0C();

    // Whether the animation starts at a random point, loops, moves the object physically, and
    // keeps playing while it's not shown
    signed char unk48_80 : 1;
    signed char unk48_40 : 1;
    signed char unk48_20 : 1;
    signed char unk48_10 : 1;
    // The animation (-1 for none), and its speed
    int unk4C;
    float unk50;
    // Its bounding sphere (local to the object), and where it is
    RwV3d unk54;
    float unk60;
    Struct_80042090_Sphere unk64;
    RpHAnimHierarchy* unk74;
};

// Registers the scripts' functions for model parts
void fn_800430EC(gmMachine* a_machine, int a_type);

#endif
