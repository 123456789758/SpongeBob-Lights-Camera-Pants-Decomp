#ifndef GAME_UNK_80193844_H
#define GAME_UNK_80193844_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/players/unk_800BE874.h"

// The generic player's behaviour part (unk_80193844.cpp). Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_800331EC;

// The object a generic player's part belongs to, as that part sees it (only what's used)
struct Struct_80193844_Object : public Struct_80021F3C {
    /* 0x70 */ bool unk70;  // moved by a script
    /* 0x74 */ float unk74;
};

// The generic player's behaviour part: walks, runs and jumps with the pad, relative to the camera
class Struct_80193844 : public Struct_800BE874 {
public:
    // In fn_801938C8
    Struct_80193844() {
        unk3A0 = unk3A1 = unk3A2 = unk3A3 = false;
        unk3A8 = 0.0f;
        unk3AC = 0.0f;
        unk39C = 0;
    }
    virtual ~Struct_80193844();
    virtual void fn_vt2C(float dt);
    // Whether the pad steers it
    // 0x801956F4
    virtual bool fn_vt48() {
        return unk39C == 0 && unk148 >= 0 && !fn_vt44();
    }
    // Its animations (and how many)
    // 0x80195764
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 9;
        return unk3B0;
    }
    // Names the animations
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);
    // Moves it
    virtual void fn_vt7C(float dt);
    // Picks its animations
    virtual void fn_vt80(const Struct_80007C74* move, Struct_8001DA18* e, Struct_80021F3C* o,
                         Struct_800331EC* mover, bool jumpAllowed, bool jumping, bool landed,
                         float dt, float fallSpeed);
    // 0x80195754
    virtual bool fn_vt84() {
        return true;
    }
    // Steps it when it isn't moving itself
    // 0x801956F0
    virtual void fn_vt88(float dt) {}
    // Whether something else has taken over the animations
    // 0x8019575C
    virtual bool fn_vt8C(float dt) {
        return false;
    }

    /* 0x39C */ int unk39C;  // 0 normal, 1 in a scripted state
    /* 0x3A0 */ bool unk3A0;  // in the air
    /* 0x3A1 */ bool unk3A1;  // landing
    /* 0x3A2 */ bool unk3A2;  // landing running
    /* 0x3A3 */ bool unk3A3;  // hurt
    /* 0x3A4 */ float unk3A4;  // how hard the landing is
    /* 0x3A8 */ float unk3A8;  // how much longer it counts as on the floor
    /* 0x3AC */ float unk3AC;  // until the pad is listened to
    // Idle, walk, run, turn, jump, land, run land, fall, hurt
    /* 0x3B0 */ Struct_8001C9D4 unk3B0[9];
};

// Makes a generic player's part for o from its data
Struct_80193844* fn_801938C8(Struct_80021F3C* o, Struct_800BEBE8_Data* data);
// Registers the scripts' functions for it
void fn_801956BC(gmMachine* a_machine);
// The script's function
int fn_801954A4(gmThread* a_thread);

#endif
