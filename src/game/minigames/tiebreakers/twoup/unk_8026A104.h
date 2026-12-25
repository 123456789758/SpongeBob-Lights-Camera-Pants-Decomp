#ifndef GAME_UNK_8026A104_H
#define GAME_UNK_8026A104_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/bonus/tetheredandweathered/unk_801257B8.h"

// Two Up: The manager (unk_8026A104.cpp): a state machine that runs the rounds of three players
// choosing combinations. Placeholder names throughout.

class Struct_8026C7D4;
class gmMachine;
class gmThread;

// The manager's object: the time a round and the wait for a button take
struct Struct_8026A104_Object : public Struct_80021F3C {
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
};

// The manager: the mode part of its object, a state machine that runs the rounds
class Struct_8026A104 : public Struct_8002CE84, public Struct_80125D00 {
public:
    Struct_8026A104();
    virtual ~Struct_8026A104();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Calls the object's script function with up to three objects
    void fn_8026AA20(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b,
                     Struct_80021F3C* c);
    // The i'th player's part (0 if it's gone)
    Struct_8026C7D4* fn_8026AD6C(int i);
    // Picks a combination that hasn't been picked
    int fn_8026ADC0();
    // Sets up the players once they're all there
    void fn_8026AEC4();
    // Starts a new round
    void fn_8026B288();
    // Gives the round to whoever has the winning combination
    void fn_8026B3CC(int winning);
    // Lets a player skip the game if only computers are playing
    void fn_8026B660();
    // Ends the game with the leader as the winner
    void fn_8026B8E4();
    // The "Round" state
    void fn_8026BAC0();
    void fn_8026BC4C(float dt);
    // The "RoundEnd" state
    void fn_8026C130();
    void fn_8026C23C(float dt);
    // The "RoundEndButtonWaiting" state
    void fn_8026C240();
    void fn_8026C24C(float dt);

    // The object it's a part of
    Struct_8026A104_Object* fn_object() const {
        return static_cast<Struct_8026A104_Object*>(Struct_80023F8C::unk4);
    }
    Struct_80125D00& fn_machine() { return *this; }

    /* 0x44 */ bool unk44;  // whether the players are set up
    /* 0x48 */ Struct_80009A94<Struct_80026CAC> unk48;  // the players
    /* 0x58 */ float unk58;  // the round's time
    /* 0x5C */ float unk5C;  // the time since the round ended
    /* 0x60 */ bool unk60[3];  // the combinations picked
    /* 0x64 */ int unk64;  // how many have been picked
    /* 0x68 */ bool unk68;  // whether the game can be skipped
};

// Makes the manager part of an object (data isn't used)
Struct_8026A104* fn_8026A730(Struct_80021F3C* o, Struct_80022270* data);
// Registers the manager's script functions
void fn_8026C77C(gmMachine* m);
// The script functions that move the manager on
int fn_8026C3FC(gmThread* a_thread);
int fn_8026C4A4(gmThread* a_thread);

#endif
