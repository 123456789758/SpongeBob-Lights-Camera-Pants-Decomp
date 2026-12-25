#ifndef GAME_UNK_8013A62C_H
#define GAME_UNK_8013A62C_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/downtown/flinginandswingin/unk_8014A890.h"

// Flingin' & Swingin': The anchor's part (unk_8013A62C.cpp): a state machine that waits and is
// slung. Placeholder names throughout.

// An anchor's part: a state machine that's Idle until a player takes it, then SlingshotLoad and
// SlingshotRelease, which blend three animations
class Struct_8013A62C : public Struct_8002CE84, public Struct_80125D00 {
public:
    Struct_8013A62C();
    virtual ~Struct_8013A62C();
    // Steps it on by dt (the state machine runs)
    virtual void fn_vt2C(float dt);
    // Switches it on: looks the place up and starts Idle
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // The object it's a part of
    // NON-MATCHING: first draft
    Struct_8014A890* fn_object() const {
        return static_cast<Struct_8014A890*>(Struct_80023F8C::unk4);
    }

    // Its state machine (its own fn_vt0C hides the machine's)
    // NON-MATCHING: first draft
    Struct_80125D00& fn_machine() { return *this; }

    // Calls the function with that name in its object's script, giving it up to two objects
    void fn_8013AF08(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b, bool delay);
    // Where it is, and where its peg is
    Struct_80007C74 fn_8013B1EC();
    Struct_80007C74 fn_8013B468();
    // Takes it, whether it's been taken, and its number
    void fn_8013B238();
    bool fn_8013B250();
    int fn_8013B258();
    // Goes to the state SlingshotLoad, SlingshotRelease and Idle
    void fn_8013B260();
    void fn_8013B398();
    void fn_8013B400();
    // Whether it's slung (done loading)
    bool fn_8013B2C8();

    // Names the animations the blender blends
    static void fn_8013AE68(void* data);

    // The states
    void fn_8013B4C8();
    void fn_8013B4CC(float dt);
    void fn_8013B514();
    void fn_8013B520(float dt);
    void fn_8013B5E4();
    void fn_8013B5F0(float dt);

    /* 0x44 */ Struct_8001CAB8 unk44;
    /* 0x11C */ Struct_8001C9D4 unk11C[3];
    // Whether a player has taken it, its number and the object that has it
    /* 0x1AC */ bool unk1AC;
    /* 0x1B0 */ int unk1B0;
    /* 0x1B4 */ Struct_80026CAC unk1B4;
    /* 0x1B8 */ float unk1B8;
};

// Makes the anchor's part for o
Struct_8013A62C* fn_8013ACB0(Struct_80021F3C* o, Struct_80022270* data);

#endif
