#ifndef GAME_UNK_80117940_H
#define GAME_UNK_80117940_H

#include "game/players/unk_800BE874.h"
#include "game/util/unk_80104D88_Matrix.h"

// Rubble Rabble: The characters' behaviour part (unk_80117940.cpp): what it's made from, what its
// states keep, the part itself and its script function. Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_800331EC;
class Struct_8001DA18;
class Struct_8011BED4;

// What the characters' behaviour part is made from (only what's read)
struct Struct_80117B64_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ const char* unkC8;
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ float unkD0[4];
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ int unkE4;
    /* 0xE8 */ float unkE8;
};

// What the states of the characters' behaviour part keep
struct Struct_80117AE0_States {
    Struct_80117AE0_States() {
        // NON-MATCHING: first draft
        unk0 = 0;
        unk4 = 0;
        unk8[0] = unk8[1] = unk8[2] = unk8[3];
        unk18 = 0;
        unk20.fn_identity();
        unk60 = 0;
        unk64 = 0;
        unk68 = 0;
        unk6C = 1;
    }

    // The swing: its step, which of the times it hits at, the times, its animation and that one's
    // speed, and where the character swings from
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8[4];
    /* 0x18 */ Struct_8001C9D4* unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ Struct_80104D88_Matrix unk20;
    // The lever's step
    /* 0x60 */ int unk60;
    // The choking: its step, how many times it has choked, and how many it does
    /* 0x64 */ int unk64;
    /* 0x68 */ int unk68;
    /* 0x6C */ int unk6C;
};

// Where the character works: the names of the two markers it stays between and of the conveyer, the
// conveyer's object, the middle of the markers, and how far from it the character can go
struct Struct_80117AE0_Places {
    Struct_80117AE0_Places() {
        // NON-MATCHING: first draft
        unkC = (Struct_80021F3C*)0;
    }

    /* 0x00 */ const char* unk0;
    /* 0x04 */ const char* unk4;
    /* 0x08 */ const char* unk8;
    /* 0x0C */ Struct_80026CAC unkC;
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ float unk1C;
};

// How the character is going
struct Struct_80117AE0_Motion {
    Struct_80117AE0_Motion() {
        // NON-MATCHING: first draft
        unk0 = 0.0f;
        unk4.z = unk4.y = unk4.x = 0.0f;
        unk10 = false;
        unk11 = false;
    }

    // How fast and which way it's going
    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_80007C74 unk4;
    // Whether it's giving way to the other character, and whether it's moving
    /* 0x10 */ bool unk10;
    /* 0x11 */ bool unk11;
};

// How the computer moves the character: when it looks at the belt next, how long it has been after
// the rock it's after, the rock's object, and how long it stays after one
struct Struct_80117AE0_Computer {
    Struct_80117AE0_Computer() {
        // NON-MATCHING: first draft
        unk0 = 0.0f;
        unk4 = 0.0f;
        unk8 = (Struct_80021F3C*)0;
    }

    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ Struct_80026CAC unk8;
    /* 0x0C */ float unkC;
};

// The characters' behaviour part, the one the object of type 0x3D keeps: it steers a character
// by the pad (or follows the conveyer rocks, when it's the computer's), playing the animation for how
// it's going (idle, walk, run, turn, swing the pick, choke, pull the lever) and telling the script
// when it starts and stops moving. The names are made up.
class Struct_80117AE0 : public Struct_800BE874 {
public:
    Struct_80117AE0() {}
    virtual ~Struct_80117AE0();
    // Switches it on (finds the places it works with)
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);

    // Puts it in a state (0 pad, 1 scripted, 2 swing, 3 choke, 4 lever), taking the one it was in out
    void fn_80117F58(int state);
    // Moves it from the pad
    void fn_8011832C(float dt);
    // Plays the animations on the controller, and tells it what's going on
    void fn_80119244();
    void fn_801192AC();
    void fn_801196F4();
    void fn_80119D24();
    // Sets the animations up
    void fn_8011A060();
    void fn_8011A1A4(Struct_800331EC* mover, Struct_8001DA18* effects);
    // Sorts out which of the two characters yields
    void fn_8011A3C4();
    // Moves it towards a rock, when it's the computer's
    void fn_8011A704(float dt);

    /* 0x39C */ int unk39C;
    /* 0x3A0 */ Struct_80117AE0_States unk3A0;
    // The animations: idle, walk, run, turn, swing, choke start, choke, choke end and lever
    /* 0x410 */ Struct_8001C9D4 unk410[9];
    /* 0x5C0 */ Struct_80117AE0_Places unk5C0;
    /* 0x5E0 */ Struct_80117AE0_Motion unk5E0;
    /* 0x5F4 */ Struct_80117AE0_Computer unk5F4;
};

// Makes the behaviour part for o from its data
Struct_80117AE0* fn_80117B64(Struct_80021F3C* o, Struct_80022270* data);

// Splits text at each sep (and adds the pieces to out)
void fn_80117940(Struct_8009A2A8 text, Struct_8004C728* out, const char* sep);

// Makes the scripts' function for the characters known to the machine
void fn_8011B534(gmMachine* a_machine);

// RR_Player_SetScriptedState(on): puts the character in or out of its scripted state
int fn_8011B458(gmThread* a_thread);

#endif
