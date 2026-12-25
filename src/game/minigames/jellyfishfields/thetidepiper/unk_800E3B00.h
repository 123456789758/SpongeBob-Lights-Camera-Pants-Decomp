#ifndef GAME_UNK_800E3B00_H
#define GAME_UNK_800E3B00_H

#include "engine/unk_types.h"
#include "game/players/unk_800BE874.h"
#include <stdlib.h>

// The Tide Piper: The jellyfish catcher's part (unk_800E3B00.cpp): a character that either plays
// the flute (calming the jellyfish around it) or swings a net (catching them), walking to a target
// or steered by a pad, with a cooldown for the flute; what it's made from, and the catcher's
// scripts' functions. Placeholder names throughout.

class gmThread;
class gmMachine;
class Struct_800331EC;
class Struct_8001DA18;

// What the catcher's part is made from: whether it plays the flute (type), how it moves with the
// flute and with the net (speeds, turns and distances, a float each), and how fast its cooldown goes
struct Struct_800E3B9C_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ int unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;
    /* 0x124 */ float unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ float unk12C;
    /* 0x130 */ float unk130;
    /* 0x134 */ float unk134;
    /* 0x138 */ float unk138;
    /* 0x13C */ float unk13C;
    /* 0x140 */ float unk140;
    /* 0x144 */ float unk144;
    /* 0x148 */ float unk148;
    /* 0x14C */ float unk14C;
    /* 0x150 */ float unk150;
    /* 0x154 */ float unk154;
    /* 0x158 */ float unk158;
    /* 0x15C */ float unk15C;
    /* 0x160 */ float unk160;
    /* 0x164 */ float unk164;
    /* 0x168 */ float unk168;
};

// The catcher's part
class Struct_800E3B9C : public Struct_800BE874 {
public:
    Struct_800E3B9C() {
        unk650 = false;
        unk651 = false;
        unk652 = false;
        unk624 = 0.0f;
        unk648 = 0;
        unk3A0 = 0;
        unk3A4 = 0;
        unk628 = 0.0f;
        unk653 = false;
        unk5FC = 0;
        unk3A8 = 0;
        unk5F0.x = unk5F0.y = unk5F0.z = 0.0f;
        unk654 = false;
        unk62C = 0.0f;
        unk630 = 0.0f;
        unk638 = fn_randRange(0.0f, 1.0f);
        unk63C = 0.0f;
        unk640 = 0.0f;
        unk644 = 1000.0f;
        unk64C = (Struct_80021F3C*)0;
    }
    virtual ~Struct_800E3B9C();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Releases it
    virtual void fn_vt0C();
    // 0x800E978C
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 9;
        return unk3BC;
    }
    // Names its animations: the flute's and the net's
    virtual void fn_vt58();

    // Its object
    Struct_80021F3C* fn_owner() { return Struct_80023F8C::unk4; }
    // Makes it readier to play the flute for what's near it
    void fn_800E4014(float dt);
    // What it does with the flute, and with the net, by how long it's been
    void fn_800E4444(float dt);
    void fn_800E4BC4(float dt);
    // Stops it playing the animation of what it's doing once that's done
    void fn_800E581C();
    void fn_800E5894();
    // Steers it by its pad
    void fn_800E5934();
    // Plays its walking animations by how fast it's going
    void fn_800E6044(Struct_800331EC* mover, Struct_8001DA18* anim);
    // Pick who to go to when it has no pad: with the flute, and with the net
    void fn_800E6280(float dt);
    void fn_800E74F8(float dt);
    // Walks it towards its target (if it has one)
    void fn_800E8558(Struct_800331EC* mover);
    // Where the middle of the jellyfish in state 3 is
    Struct_80007C74 fn_800E876C();
    // Plays its walking animations (while a script has it)
    void fn_800E88D4();

    // What it's going to
    /* 0x39C */ Struct_80026CAC unk39C;
    /* 0x3A0 */ int unk3A0;
    // Where it takes the jellyfish
    /* 0x3A4 */ Struct_80021F3C* unk3A4;
    // The catcher it's bumped into, that it's getting away from
    /* 0x3A8 */ Struct_80021F3C* unk3A8;
    /* 0x3AC */ Struct_80009A94<int> unk3AC;
    /* 0x3BC */ Struct_8001C9D4 unk3BC[9];
    // How likely the flute's player is to play it when it can
    /* 0x56C */ float unk56C;
    /* 0x570 */ float unk570;
    // The flute's player's weights for a net catcher: being its target already, having caught any
    // jellyfish and each one of them, its distance to the middle of the jellyfish in state 3
    // and facing there, and its distance to us, facing us and being behind us
    /* 0x574 */ float unk574;
    /* 0x578 */ float unk578;
    /* 0x57C */ float unk57C;
    /* 0x580 */ float unk580;
    /* 0x584 */ float unk584;
    /* 0x588 */ float unk588;
    /* 0x58C */ float unk58C;
    /* 0x590 */ float unk590;
    // ... and for a jellyfish: being its target already, its distance to the middle and facing
    // there, and its distance to us, facing us and being behind us
    /* 0x594 */ float unk594;
    /* 0x598 */ float unk598;
    /* 0x59C */ float unk59C;
    /* 0x5A0 */ float unk5A0;
    /* 0x5A4 */ float unk5A4;
    /* 0x5A8 */ float unk5A8;
    // Not used here
    /* 0x5AC */ float unk5AC;
    /* 0x5B0 */ float unk5B0;
    /* 0x5B4 */ float unk5B4;
    /* 0x5B8 */ float unk5B8;
    // The net catcher's weights for the other team's flute player: being its target already, its
    // distance, and facing us and being behind us
    /* 0x5BC */ float unk5BC;
    /* 0x5C0 */ float unk5C0;
    /* 0x5C4 */ float unk5C4;
    /* 0x5C8 */ float unk5C8;
    // ... for a jellyfish: being its target already, its nearness (this is also the least distance
    // that counts), and facing us and being behind us
    /* 0x5CC */ float unk5CC;
    /* 0x5D0 */ float unk5D0;
    /* 0x5D4 */ float unk5D4;
    /* 0x5D8 */ float unk5D8;
    // ... and for the depot: each jellyfish it's caught, how near it has to be to get the next one,
    // and its distance
    /* 0x5DC */ float unk5DC;
    /* 0x5E0 */ float unk5E0;
    /* 0x5E4 */ float unk5E4;
    /* 0x5E8 */ float unk5E8;
    // How far it gets from a catcher it's bumped into
    /* 0x5EC */ float unk5EC;
    // Where it's walking to
    /* 0x5F0 */ Struct_80007C74 unk5F0;
    // What its mover was set to before a script took it
    /* 0x5FC */ int unk5FC;
    // Whether it plays the flute (not the net)
    /* 0x600 */ int unk600;
    /* 0x604 */ int unk604;
    // How far in front of it the net reaches, and how wide it is
    /* 0x608 */ float unk608;
    /* 0x60C */ float unk60C;
    // The part of the net's animation it catches in
    /* 0x610 */ float unk610;
    /* 0x614 */ float unk614;
    // How long the flute takes to cool down, and the angle it has an effect in
    /* 0x618 */ float unk618;
    /* 0x61C */ float unk61C;
    // How far away it has an effect
    /* 0x620 */ float unk620;
    // How cooled down the flute is
    /* 0x624 */ float unk624;
    // The time since it last chose what to do
    /* 0x628 */ float unk628;
    // Goes up while the other team's catchers or jellyfish are near (it plays the flute over 1)
    /* 0x62C */ float unk62C;
    // How likely it is to swing the net: 1 for each of its team's jellyfish in reach, and half
    // less for each that isn't anyone's
    /* 0x630 */ float unk630;
    // How far it keeps from the king jellyfish
    /* 0x634 */ float unk634;
    // The time until it looks for the king jellyfish again, and where that is
    /* 0x638 */ float unk638;
    /* 0x63C */ float unk63C;
    /* 0x640 */ float unk640;
    /* 0x644 */ float unk644;
    // How many jellyfish it's caught
    /* 0x648 */ int unk648;
    // The object it's walking to
    /* 0x64C */ Struct_80026CAC unk64C;
    /* 0x650 */ bool unk650;
    /* 0x651 */ bool unk651;
    /* 0x652 */ bool unk652;
    // Whether a script has it, and whether it's walking to its target
    /* 0x653 */ bool unk653;
    /* 0x654 */ bool unk654;
};

// Makes the catcher's part for o from its data
Struct_800E3B9C* fn_800E3B9C(Struct_80021F3C* o, Struct_800E3B9C_Data* data);

// Calls a script function of o with other as its parameter, and with an int as its parameter
void fn_800E92A0(Struct_80021F3C* o, const char* name, Struct_80021F3C* other);
void fn_800E9520(Struct_80021F3C* o, const char* name, int* value);

// The catcher's scripts' functions, and what registers them
int fn_800E9158(gmThread* a_thread);
void fn_800E9260(gmMachine* a_machine);
int fn_800E8C8C(gmThread* a_thread);
int fn_800E8D50(gmThread* a_thread);
int fn_800E8E1C(gmThread* a_thread);
int fn_800E8FB0(gmThread* a_thread);
int fn_800E9080(gmThread* a_thread);

#endif
