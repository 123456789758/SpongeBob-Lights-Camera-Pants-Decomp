#ifndef GAME_UNK_800DC2D4_H
#define GAME_UNK_800DC2D4_H

#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/util/unk_80104D88_Matrix.h"

// The flying movement part (kind 5): an object that flies to a target (a point, a waypoint, near or
// in front of something) at its own speed, turning to face where it's going and keeping its up
// direction. Its scripts' functions (IMoveFly...) are in unk_800DC2D4.cpp. Placeholder names throughout.

class gmMachine;

class Struct_800DC534 : public Struct_80031DC8 {
public:
    Struct_800DC534();
    virtual ~Struct_800DC534();
    virtual void fn_vt2C(float dt);
    virtual void fn_vt0C();
    // 0x800DF1B8
    // Its kind
    virtual int fn_vt4C() { return 5; }
    // 0x800DF1C0
    // The target
    virtual Struct_80007C74* fn_vt80() { return &unkC0; }
    // 0x800DF194
    // Sets the target
    virtual void fn_vt84(const Struct_80007C74* target) {
        unkC0 = *target;
    }
    // 0x800DF1C8
    // Its top speed, acceleration, deceleration and speed
    virtual float fn_vt88() { return unkD0; }
    // 0x800DF18C
    virtual void fn_vt8C(float f) { unkD0 = f; }
    // 0x800DF1D0
    virtual float fn_vt90() { return unkD4; }
    // 0x800DC060
    virtual void fn_vt94(float f) { unkD4 = f; }
    // 0x800DF1D8
    virtual float fn_vt98() { return unkD8; }
    // 0x800DF184
    virtual void fn_vt9C(float f) { unkD8 = f; }
    // 0x800DF1E0
    virtual float fn_vtA0() { return unkCC; }
    // 0x800DF1B0
    virtual void fn_vtA4(float f) { unkCC = f; }
    // 0x800DF1E8
    // How fast it turns (in degrees a second)
    virtual float fn_vtA8() { return 57.295776f * unkDC; }
    // 0x800DF174
    virtual void fn_vtAC(float degrees) { unkDC = 0.017453292f * degrees; }

    // Pushes it by v at once
    void fn_push(const Struct_80007C74& v) {
        // NON-MATCHING: first draft
        unk114 = true;
        unk108.x += v.x;
        unk108.y += v.y;
        unk108.z += v.z;
    }

    // Turns towards the target
    void fn_800DCB60(float dt);
    // Turns its frame's up direction from one direction to another, by at most angle (true once it's
    // there)
    bool fn_800DCC34(Struct_80007C74 from, Struct_80007C74 to, float angle);
    // Speeds up and slows down, and works out when it's there
    void fn_800DD018(float dt);
    // Moves it
    void fn_800DD548(float dt);
    // Turns it upright every so often, and puts it where it is
    void fn_800DD8EC(float dt);
    // Works out how fast it's going
    void fn_800DDD18(float dt);

    // Its frame's matrix (this frame)
    /* 0x80 */ Struct_80104D88_Matrix unk80;
    // The target
    /* 0xC0 */ Struct_80007C74 unkC0;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    // How fast it turns, and how fast its up direction turns
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    // Its up direction
    /* 0xE8 */ Struct_80007C74 unkE8;
    /* 0xF4 */ float unkF4;
    // How fast it moved last frame
    /* 0xF8 */ Struct_80007C74 unkF8;
    /* 0x104 */ float unk104;
    // A push that moves it at once
    /* 0x108 */ Struct_80007C74 unk108;
    /* 0x114 */ bool unk114;
};

// Makes a flying movement part for o from its data
Struct_80031DC8* fn_800DC2D4(Struct_80021F3C* o, Struct_80024768* data);
// Registers the scripts' functions for flying movement parts on the game objects' type
void fn_800DF148(gmMachine* a_machine, int a_type);

#endif
