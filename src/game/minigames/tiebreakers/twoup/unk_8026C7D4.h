#ifndef GAME_UNK_8026C7D4_H
#define GAME_UNK_8026C7D4_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/players/unk_800BE874.h"

// Two Up: The player part: an animated character and a state machine that picks a combination each
// round (unk_8026C7D4.cpp). Placeholder names throughout.

class gmMachine;
class gmThread;

// The player part: the mode part of the player object
class Struct_8026C7D4 : public Struct_800BE874, public Struct_80125D00 {
public:
    Struct_8026C7D4();
    virtual ~Struct_8026C7D4();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();
    // 0x8026DA04
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 6;
        return unk3B8;
    }
    // Names its animations
    virtual void fn_vt58();

    // Calls the object's script function with a number
    void fn_8026D110(const Struct_8009A2A8& name, int v);
    // Sets the seat it's in
    void fn_8026D368(int v);
    // Whether its pad's button to go on has been pressed
    bool fn_8026D370();
    // Sets its number in the game
    void fn_8026D40C(int v);
    // Gets it ready for a new round
    void fn_8026D414();
    // The "Idle" state
    void fn_8026D488();
    void fn_8026D48C(float dt);
    // The "Round" state
    void fn_8026D4D4();
    void fn_8026D57C(float dt);
    // The "RoundEnd" state
    void fn_8026D7D8();
    void fn_8026D7E4(float dt);

    // 0x8026D9A0
    // Picks a combination and tells the script
    void fn_8026D9A0(int v) {
        unk4E0 = v;
        unk4EC = 1;
        fn_8026D110("OnCombinationChosen", unk4E0);
    }

    // Records how the round went, counting a win
    void fn_setResult(int result) {
        unk4E4 = result;
        if (unk4E4 == 0) {
            unk4E8++;
        }
    }
    // The combination it's picked (-1 if none)
    long fn_combination() const { return unk4E0; }
    Struct_80125D00& fn_machine() { return *this; }

    /* 0x3B8 */ Struct_8001C9D4 unk3B8[6];  // its animations
    /* 0x4D8 */ Struct_80026CAC unk4D8;  // the manager's object
    /* 0x4DC */ int unk4DC;  // the seat
    /* 0x4E0 */ long unk4E0;  // the combination picked (-1 if none)
    /* 0x4E4 */ int unk4E4;  // the round's result (0 won, 1 lost)
    /* 0x4E8 */ int unk4E8;  // the rounds won
    /* 0x4EC */ int unk4EC;
    /* 0x4F0 */ bool unk4F0;  // whether it's done choosing
    /* 0x4F4 */ int unk4F4;  // its number in the game
    /* 0x4F8 */ float unk4F8;  // when a computer picks
};

// Makes the player part of an object from its data
Struct_8026C7D4* fn_8026CE04(Struct_80021F3C* o, Struct_800BEBE8_Data* data);
// Registers the player's script functions
void fn_8026D948(gmMachine* m);

#endif
