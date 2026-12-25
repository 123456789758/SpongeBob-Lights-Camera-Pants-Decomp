#ifndef GAME_UNK_8021E170_H
#define GAME_UNK_8021E170_H

#include "engine/unk_types.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/input/unk_80029550.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"

// Rock, Paper, Scissors: The player (unk_8021E170.cpp). The names are made up.

class gmMachine;
class gmThread;
class Struct_8021AF54;

// Whether a button of pad was just pressed
static inline bool fn_pressed(Struct_80029550* pad, int button) {
    // NON-MATCHING: first draft
    unsigned char mapped = pad->unkC != 0 ? pad->unkC[button] : button;
    int bit = 1 << mapped;
    return (pad->unk18 & bit) != 0 && (pad->unk14 & bit) == 0;
}

// A player's mode part (IThinkRPSPlayer): a character that runs a state machine
class Struct_8021E170 : public Struct_800BE874, public Struct_80125D00 {
public:
    Struct_8021E170();
    virtual ~Struct_8021E170();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    using Struct_80125D00::fn_vt0C;
    virtual void fn_vt18();
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();

    // The manager's part (0 if its object has been freed)
    Struct_8021AF54* fn_getManager() const;
    // Plays the i'th animation
    void fn_playAnim(int i) {
        // NON-MATCHING: first draft
        unk68.fn_8001CE00(fn_object()->unk30);
        unk3B8[i].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
    // Calls a function of its object's script, with the players given
    void fn_8021EB30(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b);
    // Puts its object at pos
    void fn_8021EE14(const float* pos);
    // Sets its character
    void fn_8021EEF8(int v);
    // Gets ready for the next round (and for a new stage)
    void fn_8021EF00(bool newStage);
    // Counts a round as won, and gets the count
    void fn_8021EF94();
    int fn_8021EFA4();
    // Whether its pad's continue button was just pressed
    bool fn_8021EFAC();

    // The states
    void fn_8021F048();
    void fn_8021F064(float dt);
    void fn_8021F0AC();
    void fn_8021F0B0(float dt);
    void fn_8021F540();
    void fn_8021F544(float dt);
    void fn_8021F638();
    void fn_8021F63C(float dt);

    // Its two animations
    /* 0x3B8 */ Struct_8001C9D4 unk3B8[2];
    /* 0x418 */ Struct_80026CAC unk418;  // the manager's object
    /* 0x41C */ int unk41C;              // its character
    /* 0x420 */ bool unk420;
    /* 0x424 */ int unk424;              // its hand (0 to 2, -1 struck late, -2 none yet)
    /* 0x428 */ bool unk428;             // struck early
    /* 0x42C */ int unk42C;              // the rounds it has won
};

// Makes a player's part for o from its data
Struct_8021E170* fn_8021E898(Struct_80021F3C* o, Struct_80022270* data);
// Registers the player's script functions
void fn_8021F7EC(gmMachine* a_machine);

#endif
