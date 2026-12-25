#ifndef GAME_UNK_80120D98_H
#define GAME_UNK_80120D98_H

#include "engine/objects/parts/unk_80032EE0.h"
#include "game/players/unk_800BE874.h"

// Machine Meltdown: The repairing player (unk_80120D98.cpp): the behaviour part of the player (type
// 0x3F) that walks about, steered by a pad or by itself, and stops to repair what the manager (type
// 0x4F) tells it to: a gesture on the pad (or a delay for the computer's player) plays one of the
// repair animations, and the scripts hear when it starts, goes on and ends. Placeholder names
// throughout.

class gmThread;
class gmMachine;
class Struct_8001DA18;

// What the player's part is made from: what the characters' parts have, then the name of the
// manager's object and the distance it keeps from the other player
struct Struct_80120E1C_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ float unkC8;
};

// How the player's part is set up
struct Struct_80120E1C_Settings {
    Struct_80120E1C_Settings() {
        // NON-MATCHING: first draft
        unk0 = 0;
        unk4 = (Struct_80021F3C*)0;
        unk8 = 4.0f;
    }
    // The name of the manager's object, and its handle; how close it keeps to the other player
    /* 0x00 */ const char* unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ float unk8;
};

// The repair the player's part is at
struct Struct_80120D98_Repair {
    Struct_80120D98_Repair() {
        // NON-MATCHING: first draft
        unk0 = (Struct_80021F3C*)0;
        unk4 = (Struct_80021F3C*)0;
        unk8 = 0;
        unkC = 0;
        unk10 = 0.5f;
        unk14 = 0.0f;
        unk18 = 0;
        unk1C = 0;
        unk20 = 1;
        unk24[0] = 0;
        unk64 = 0;
        unk68 = 0.0f;
        unk6C = 1.0f;
    }
    // What it repairs (the place and the object), and the animation it plays
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ Struct_8001C9D4* unk8;
    // How far the repair is: 0 not at it, 1 starting, 2 going, 3 half way
    /* 0x0C */ int unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    // How the gesture goes (1 a button, 2 a circle, 3 a flick), which animation, and how long
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ int unk20;
    /* 0x24 */ char unk24[0x40];
    // How far round the circle it is, and the direction it looks for next
    /* 0x64 */ int unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
};

// What the player without a pad is after
struct Struct_80120D98_Goal {
    Struct_80120D98_Goal() {
        // NON-MATCHING: first draft
        unk0 = (Struct_80021F3C*)0;
        unk4 = (Struct_80021F3C*)0;
        unk8 = (Struct_80021F3C*)0;
        unkC = 0.0f;
    }
    // What it heads for, what the other player is heading for and what it repairs
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ Struct_80026CAC unk8;
    /* 0x0C */ float unkC;
};

// The player's part: it keeps its eleven repair animations after the four it walks with, the
// manager it works for, the two players' meeting distance, where it was (to give its speed), the
// object it's repairing, what it's heading for, and the state of the repair gesture
class Struct_80120D98 : public Struct_800BE874 {
public:
    Struct_80120D98() {
        // NON-MATCHING: first draft
        unk684 = 0;
        unk688.x = 0.0f;
        unk688.y = 0.0f;
        unk688.z = 0.0f;
    }
    virtual ~Struct_80120D98();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on (finds the manager's object, and tells it)
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    // Names the animations
    virtual void fn_vt58();

    // Walks about on its own, steered by a pad or by its own decisions
    void fn_80121334(float dt);
    // Plays the walking animations by how fast it goes
    void fn_801248E4(Struct_800331EC* mover, Struct_8001DA18* anim);
    // Turns to the repair and pulls itself in, then watches the gesture and the animation
    void fn_80122CC4(float dt);
    // Whether the gesture (or the computer's delay) says to start repairing
    bool fn_80122248(float dt);
    // Tells a script it is repairing (OnRepair with the other object, how well it does it and a name)
    void fn_80122758(Struct_80021F3C* self, Struct_80021F3C* target, float strength);
    // Tells the object's script about the repair (the name of the function; it gets the animation)
    void fn_80122A70(Struct_80021F3C* self, const char* name);
    // Plays the state's animations and does what the player without a pad decides
    void fn_801221E0();
    // Chooses where the player without a pad goes, and whether it repairs
    void fn_80123548(float dt);

    // Changes what it is doing (unk684)
    void fn_setState(int state) {
        // NON-MATCHING: first draft
        if (unk684 != state) {
            switch (unk684) {
            case 1: {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
                mover->fn_vt64(0x409);
                mover->fn_vt98(0.0f);
                mover->fn_vt54(0);
                break;
            }
            case 2:
                unk6A0.unkC = 0;
                break;
            }
            switch (state) {
            case 1: {
                Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
                mover->fn_vt64(0x400);
                mover->fn_vt98(unk39C[2].unk0 != 0 ? unk39C[2].unk0->unk14 : 0.0f);
                mover->fn_vt54(0);
                break;
            }
            case 2:
                unk6A0.unkC = 1;
                break;
            }
            unk684 = state;
        }
    }
    // Forgets what it repairs
    void fn_resetRepair() {
        // NON-MATCHING: first draft
        unk6A0.unk0 = (Struct_80021F3C*)0;
        unk6A0.unk4 = (Struct_80021F3C*)0;
        unk6A0.unk8 = 0;
        unk6A0.unkC = 0;
        unk6A0.unk10 = 0.5f;
        unk6A0.unk18 = 0;
        unk6A0.unk1C = 0;
        unk6A0.unk64 = 0;
        unk6A0.unk68 = 0.0f;
        unk6A0.unk6C = 1.0f;
        unk710.unkC = 0.0f;
    }

    // Its eleven repair animations come after the idle, walk, run and turn ones
    /* 0x39C */ Struct_8001C9D4 unk39C[15];
    // Its settings
    /* 0x66C */ Struct_80120E1C_Settings unk66C;
    // Where it started
    /* 0x678 */ Struct_80007C74 unk678;
    // What it is doing: 0 walking, 1 scripted, 2 repairing
    /* 0x684 */ int unk684;
    // How fast it is going, and where it was
    /* 0x688 */ Struct_80007C74 unk688;
    /* 0x694 */ Struct_80007C74 unk694;
    // Its repair, and where it goes when there's no pad
    /* 0x6A0 */ Struct_80120D98_Repair unk6A0;
    /* 0x710 */ Struct_80120D98_Goal unk710;
};

// Makes the player's part for o from its data
Struct_80120D98* fn_80120E1C(Struct_80021F3C* o, Struct_80022270* objectData);

// The scripts' functions for the player: its scripted state, its repair target (and clearing it)
int fn_80124B30(gmThread* a_thread);
int fn_80124D78(gmThread* a_thread);
int fn_80125330(gmThread* a_thread);
// The player's repair spot, and its manager's object
int fn_80125408(gmThread* a_thread);
int fn_801254E0(gmThread* a_thread);

// Registers the scripts' functions for the player
void fn_80125604(gmMachine* a_machine);

#endif
