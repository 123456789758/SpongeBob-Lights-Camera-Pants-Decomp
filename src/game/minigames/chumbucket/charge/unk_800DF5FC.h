#ifndef GAME_UNK_800DF5FC_H
#define GAME_UNK_800DF5FC_H

#include "engine/unk_types.h"
#include "game/players/unk_800BE874.h"

// Charge!: The charger's part and its scripts' functions (unk_800DF5FC.cpp): the part of a
// character that's charged up at a charger, and takes the checkpoints by discharging at them.
// Placeholder names throughout.

class gmThread;
class gmMachine;
class Struct_80029550;
class Struct_800331EC;
class Struct_8001DA18;

// Does nothing (what the model is given to call)
void fn_800DFB28();

// What the charger's part is made from: how many checkpoints there are (and the first part of
// their names), how many chargers (and theirs), how near a checkpoint it has to be to use it, the
// name of the object that's after it, and how long it leaves a checkpoint it's used alone
struct Struct_800DF6D0_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ int unkC8;
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ int unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ const char* unkD8;
    /* 0xDC */ float unkDC;
};

// Something the charger's part goes to (a charger or a checkpoint), and which step of it it's at
struct Struct_800DF6D0_Target {
    Struct_800DF6D0_Target() : unk4(0) { unk0 = 0; }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;
};

// What the chargers' names start with, how many there are, and the chargers
struct Struct_800DF6D0_Chargers {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ Struct_80009A94<Struct_80026CAC> unk8;
};

// The charger's part: a state machine (walking about 0, held by a script 1, being charged 2,
// discharging at a checkpoint 3) steering the
// object along with its animations, holding a charge that goes down with time
class Struct_800DF6D0 : public Struct_800BE874 {
public:
    Struct_800DF6D0() : unk52C(0.0f), unk53C(1.0f) {
        unk520 = 0;
        unk51C = 0.0f;
        unk590 = false;
        unk570 = 0;
    }
    virtual ~Struct_800DF6D0();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on: finds the checkpoints and the chargers
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Switches it off
    virtual void fn_vt18();
    // 0x800E3830
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 8;
        return unk39C;
    }
    // Names its animations: idle, walk, run, turn, attack, generate, zapped and big zapped
    virtual void fn_vt58();

    // Its object
    Struct_80021F3C* fn_owner() { return Struct_80023F8C::unk4; }
    // Takes dt's worth of charge
    void fn_charge(float dt) {
        unk51C += dt * fn_800BF968(1, false, unk150);
        if (unk51C > 1.0f) {
            unk51C = 1.0f;
        }
    }
    // Switches to a state (and sets up the animation it plays)
    void fn_800DFC44(int state);
    // What it does in each state, and where it walks by itself, by how long it's been
    void fn_800DFFE8(float dt);
    void fn_800E07D4();
    void fn_800E0AB4(float dt);
    void fn_800E13B4();
    // Picks where to go when it has no pad
    void fn_800E1B34(float dt);
    // Tells the script of o that other has touched it
    void fn_800E083C(Struct_80021F3C* o, Struct_80021F3C* other);
    // Starts the blends between its walking animations
    void fn_800E25B0(Struct_800331EC* mover, Struct_8001DA18* anim);
    // Tells the script of the nearest checkpoint that it's there with a charge
    void fn_800E26EC();
    // Pushes its object away from a checkpoint it's too close to
    void fn_800E2BE0();

    /* 0x39C */ Struct_8001C9D4 unk39C[8];
    // How much it's charged (0 to 1), and what it's doing
    /* 0x51C */ float unk51C;
    /* 0x520 */ int unk520;
    // The object it's being charged by, what it's doing there (0 standing, 1 being charged), how
    // long it's left of that, and whether it's pressed the button
    /* 0x524 */ Struct_800DF6D0_Target unk524;
    /* 0x52C */ float unk52C;
    /* 0x530 */ bool unk530;
    // The checkpoint it's discharging at, how far along that is (0 starting, 1 turning to it, 2
    // and 3 attacking, -1 done), and how near a checkpoint it has to be to use it
    /* 0x534 */ Struct_800DF6D0_Target unk534;
    /* 0x53C */ float unk53C;
    // The checkpoints, how long it still leaves each alone, and how long that starts at
    /* 0x540 */ Struct_80009A94<Struct_80026CAC> unk540;
    /* 0x550 */ Struct_80009A94<float> unk550;
    /* 0x560 */ float unk560;
    // How many checkpoints there are and what their names start with, and the object that's after
    // it (and its name)
    /* 0x564 */ int unk564;
    /* 0x568 */ const char* unk568;
    /* 0x56C */ const char* unk56C;
    /* 0x570 */ Struct_80026CAC unk570;
    /* 0x574 */ Struct_800DF6D0_Chargers unk574;
    /* 0x58C */ float unk58C;
    // Whether it's still walking to where it's going by itself
    /* 0x590 */ bool unk590;
};

// Makes the charger's part for o from its data
Struct_800DF6D0* fn_800DF6D0(Struct_80021F3C* o, Struct_800DF6D0_Data* data);

// The scripts' functions of the charger's object
int fn_800E2F40(gmThread* a_thread);
int fn_800E30AC(gmThread* a_thread);
int fn_800E31E8(gmThread* a_thread);
int fn_800E32B4(gmThread* a_thread);
int fn_800E3404(gmThread* a_thread);
int fn_800E35A4(gmThread* a_thread);
// Registers the scripts' functions of the charger's and the catcher's objects
void fn_800E3708(gmMachine* machine);

#endif
