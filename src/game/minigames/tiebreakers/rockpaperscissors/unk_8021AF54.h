#ifndef GAME_UNK_8021AF54_H
#define GAME_UNK_8021AF54_H

#include "engine/unk_types.h"
#include "engine/util/unk_8009A140.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"
#include "game/minigames/tiebreakers/rockpaperscissors/unk_8021AC88.h"

class gmThread;
class gmMachine;
class Struct_8021E170;

// Rock, Paper, Scissors: The manager part (unk_8021AF54.cpp). The names are made up.

// One match of the bracket: the players that play it and its winner
struct Struct_8021AF54_Match {
    // Inline in the manager's set up
    Struct_8021AF54_Match(int a, int b) : unk0(a), unk4(b), unk8(-1) {}
    // Inline: notes who won
    void fn_setWinner(int i) { unk8 = i; }

    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
};

// The manager's part (IThinkRPSManager): it runs the states of the game
class Struct_8021AF54 : public Struct_8002CE84, public Struct_80125D00 {
public:
    Struct_8021AF54();
    virtual ~Struct_8021AF54();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    using Struct_80125D00::fn_vt0C;
    virtual void fn_vt18();

    Struct_8021AC88* fn_object() const {
        return static_cast<Struct_8021AC88*>(Struct_80023F8C::unk4);
    }

    // Calls a function of its object's script, with the objects given or a number
    void fn_8021BA84(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b);
    void fn_8021BD68(const Struct_8009A2A8& name, int n);
    // The i'th player's part (0 if it has been freed)
    Struct_8021E170* fn_8021BFC0(int i);
    // Who won the round (0 or 1, 2 a draw, 3 both struck early)
    int fn_8021C014();
    // The index of the player playing against o
    int fn_8021C158(Struct_80021F3C* o);
    // Sets up the players and the bracket
    void fn_8021C1D4();
    // Judges the match after a round
    void fn_8021C5A4();
    // Lets the players skip a stage of computer players
    void fn_8021C8C0();
    void fn_8021CAC8();

    // The states
    void fn_8021CDA4();
    void fn_8021CE6C(float dt);
    void fn_8021CE70();
    void fn_8021D074(float dt);
    void fn_8021D078();
    void fn_8021D1F0(float dt);
    void fn_8021D3C8();
    void fn_8021D638(float dt);
    void fn_8021D63C();
    void fn_8021D648(float dt);

    /* 0x44 */ bool unk44;  // it has started
    /* 0x48 */ Struct_80009A94<Struct_80026CAC> unk48;  // the players
    /* 0x58 */ int unk58;   // the two playing
    /* 0x5C */ int unk5C;
    /* 0x60 */ int unk60;   // how many stages there are
    /* 0x64 */ int unk64;   // how many rounds win a stage
    /* 0x68 */ int unk68;   // the stage
    /* 0x6C */ int unk6C;   // the draws in a row
    /* 0x70 */ Struct_80009A94<Struct_8021AF54_Match> unk70;
    /* 0x80 */ float unk80;  // the time in the countdown
    /* 0x84 */ bool unk84[3];  // the countdown's beats that have been called
    /* 0x88 */ int unk88;   // the last round's result
    /* 0x8C */ float unk8C;
    /* 0x90 */ bool unk90;  // the stage can be skipped
    /* 0x91 */ bool unk91;  // the stage has been skipped
};

// Makes a manager's part for o
Struct_8021AF54* fn_8021B7C0(Struct_80021F3C* o, Struct_80022270* data);
// Registers the manager's script functions
void fn_8021E040(gmMachine* a_machine);

#endif
