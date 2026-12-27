#ifndef GAME_UNK_800F6150_H
#define GAME_UNK_800F6150_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "game/players/unk_800BE874.h"

// Tethered & Weathered: The tightrope walker's behaviour (unk_800F6150.cpp): the part that runs the
// walker on its rope, steered by a pad or by itself, walking, jumping, attacking and tumbling off.
// Placeholder names throughout.

class gmThread;
class gmMachine;
class Struct_800FCFFC;
class Struct_80029550;
class Struct_800F8B90;

// The walker's behaviour part
class Struct_800F6150 : public Struct_800BE874 {
public:
    Struct_800F6150();
    virtual ~Struct_800F6150();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();
    // 0x800F8B80
    // The array of animations the walker blends (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 8;
        return unk39C;
    }
    // Names the animations: idle, run, jump and the rest
    virtual void fn_vt58();

    // Its owner
    Struct_800FCFFC* fn_owner();
    // Steers it by the pad (or lets it choose), and plays what it's doing
    void fn_800F6460(float dt);
    // Chooses what it does without a pad
    void fn_800F7578(bool* jump, bool* launch, float dt);
    // Turns the walking animations on and off by how fast it's going
    void fn_800F7E68(Struct_800331EC* mover, Struct_8001DA18* anim);
    // Keeps it away from the other walker
    void fn_800F81C4();
    // Plays the animations (while the script has it)
    void fn_800F8320(float dt);
    // Starts the tumble
    void fn_800F84D0();
    // Whether it's tumbling, and whether it's done (or starts to walk)
    bool fn_800F8764();
    bool fn_800F8784();

    /* 0x39C */ Struct_8001C9D4 unk39C[8];
    /* 0x51C */ float unk51C;
    /* 0x520 */ float unk520;
    /* 0x524 */ float unk524;
    /* 0x528 */ int unk528;
    /* 0x52C */ bool unk52C;
    /* 0x52D */ bool unk52D;
    /* 0x530 */ int unk530;
    /* 0x534 */ unsigned int unk534;
    /* 0x538 */ int unk538;
    /* 0x53C */ float unk53C;
    /* 0x540 */ float unk540;
    /* 0x544 */ float unk544;
    /* 0x548 */ float unk548;
    /* 0x54C */ float unk54C;
    /* 0x550 */ int unk550;
    /* 0x554 */ float unk554;
    /* 0x558 */ bool unk558;
    /* 0x55C */ float unk55C;
    /* 0x560 */ float unk560;
    /* 0x564 */ float unk564;
    /* 0x568 */ float unk568;
    /* 0x56C */ float unk56C;
    /* 0x570 */ float unk570;
    /* 0x574 */ float unk574;
    /* 0x578 */ float unk578;
};

// Makes the part for o from its data
Struct_800F6150* fn_800F61D4(Struct_80021F3C* o, Struct_80022270* data);

// Registers the scripts' functions for the walker
void fn_800F8B40(gmMachine* a_machine);

#endif
