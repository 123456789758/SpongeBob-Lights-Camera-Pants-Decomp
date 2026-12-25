#ifndef GAME_UNK_80165F14_H
#define GAME_UNK_80165F14_H

#include "engine/unk_types.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8009A140.h"
#include "game/players/unk_800BE874.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/minigames/krustykrab/orderup/unk_80161FC4.h"

// Order Up: The waiter (unk_80165F14.cpp): a character that stands at one of four spots, steps
// between them with the pad's stick, takes orders from the counter, collects trays, and delivers
// them, telling its object's script at each step. The names are made up.

class gmThread;
class gmMachine;

// The waiter's data: what its base reads, and then the spots it stands at
struct Struct_80165F98_Data {
    /* 0x00 */ Struct_800BEBE8_Data unk0;
    // The object that's the manager, and how long its steps are
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ float unkC8;
    // The names of the objects at its four spots
    /* 0xCC */ const char* unkCC[4];
    /* 0xDC */ float unkDC;
    // How many orders it takes at once, how long between its steps, and the bone it carries trays on
    /* 0xE0 */ int unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ const char* unkE8;
    // How its model is turned (in degrees), and where it carries trays
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
};

// One of the spots a waiter stands at: the object there, and where it is
struct Struct_80165F98_Spot {
    Struct_80165F98_Spot(const char* name) {
        // NON-MATCHING: first draft
        unk0 = name;
        unk10.fn_set(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        unk10.fn_setFlags(0);
    }

    /* 0x00 */ const char* unk0;
    /* 0x10 */ Struct_80104D88_Matrix unk10;
};

// The waiter's part (the object type 0x4C). It is in one of nine states: nothing, stepping to a
// spot, waiting, and the ones that play an animation (throwing and collecting trays, delivering,
// taking orders)
class Struct_80165F14 : public Struct_800BE874 {
public:
    // In its first state, at the second spot, with nothing to carry
    Struct_80165F14() {
        // NON-MATCHING: first draft
        unk39C = 2;
        unk3DC = 0;
        unk3D4 = new Struct_801623B0;
        unk430 = 1;
        unk434 = false;
        unk490 = 0;
        unk3AC = -1;
        unk494 = false;
        fn_80169C4C();
    }
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual ~Struct_80165F14();
    // Switches it on, and releases it
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Names its animations
    virtual void fn_vt58();

    // Steps it on in its states
    void fn_80166958(float dt);
    void fn_80166EE0();
    void fn_80167038(float dt);
    void fn_80167524(float dt);
    void fn_80167820(float dt);
    void fn_80167C10(float dt);
    void fn_80168080(float dt);
    void fn_801684A8(float dt);
    void fn_80168F64(float dt);
    // Reacts to the spot it's at (and what it carries) by starting the state that does something
    // there
    void fn_80169430(int spot);
    // Steps to the spot on its left or right
    void fn_801698FC(bool left);
    // Forgets the button presses
    void fn_80169C4C();
    // Whether the presses answer the orders
    bool fn_80169C84();
    // Gives the orders random colours
    void fn_80169CBC();
    // The button for a colour
    int fn_80169E3C(int button);
    // The manager's part (0 if it's gone)
    Struct_8016275C* fn_8016A6A4();

    // Starts being in a state
    void fn_enterState(int next);
    // Changes its state (once it's done starting, if it still is)
    void fn_changeState(int next);
    // Stops its object and puts it upright
    void fn_standUp(Struct_80031DC8* mover);

    // Which state it's in (2 while it waits for the state to change)
    /* 0x39C */ int unk39C;
    // How long it waits before it takes a step
    /* 0x3A0 */ float unk3A0;
    // How likely it is to take the other colour
    /* 0x3A4 */ float unk3A4;
    /* 0x3A8 */ float unk3A8;
    /* 0x3AC */ int unk3AC;
    // The spots it stands at
    /* 0x3B0 */ Struct_80165F98_Spot* unk3B0[4];
    /* 0x3C0 */ float unk3C0;
    /* 0x3C4 */ float unk3C4;
    /* 0x3C8 */ float unk3C8;
    // The spot it came from
    /* 0x3CC */ int unk3CC;
    /* 0x3D0 */ float unk3D0;
    // The trays it carries
    /* 0x3D4 */ Struct_801623B0* unk3D4;
    // The bone it carries them on, the state it changes to, and the name of the manager's object
    /* 0x3D8 */ const char* unk3D8;
    /* 0x3DC */ int unk3DC;
    /* 0x3E0 */ const char* unk3E0;
    /* 0x3E4 */ Struct_80026CAC unk3E4;
    /* 0x3E8 */ int unk3E8;
    // Where it is in its state
    /* 0x3EC */ int unk3EC;
    /* 0x3F0 */ Struct_80104D88_Matrix unk3F0;
    // The spot it's at
    /* 0x430 */ int unk430;
    /* 0x434 */ bool unk434;
    // The orders' colours it has to press, and the ones it has
    /* 0x438 */ int unk438[10];
    /* 0x460 */ int unk460[10];
    // How many it has pressed, and how many it has to
    /* 0x488 */ int unk488;
    /* 0x48C */ int unk48C;
    /* 0x490 */ Struct_80165060_Order* unk490;
    /* 0x494 */ bool unk494;
    /* 0x498 */ Struct_8001C9D4 unk498[10];
};

// Makes a waiter's part for o from its data
Struct_8002CE84* fn_80165F98(Struct_80021F3C* o, Struct_80165F98_Data* data);
// Registers the scripts' functions for the waiter
void fn_8016A674(gmMachine* a_machine);

#endif
