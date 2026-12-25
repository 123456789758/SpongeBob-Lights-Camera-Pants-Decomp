#ifndef GAME_UNK_8016A718_H
#define GAME_UNK_8016A718_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include <stdlib.h>

// Machine Meltdown: The manager (unk_8016A718.cpp): it keeps the machines, which of them is the
// main one (the one the others need), and the two players' objects, and works out which machine
// needs repairing the most and how efficient they are. The names are made up.

class gmMachine;
class gmThread;

// The machines' manager (the part of the object of type 0x4F): every machine, the main one, and the
// two players
class Struct_8016A718 : public Struct_8002CE84 {
public:
    Struct_8016A718() : Struct_8002CE84(0, 4, 0) {
        // NON-MATCHING: first draft
        unk38 = -1;
        unk3C[0] = unk3C[1] = (Struct_80021F3C*)0;
        unk44 = 0;
        unk48 = (float)rand() / 32767.0f * 10.0f + 0.0f;
    }
    virtual ~Struct_8016A718();
    // Releases it
    virtual void fn_vt0C();
    // Steps it on by dt: every so often the players swap places
    virtual void fn_vt2C(float dt);

    // Adds a machine, and makes o the main one
    void fn_8016AA00(Struct_80021F3C* o);
    void fn_8016AA6C(Struct_80021F3C* o);
    // Adds a player
    void fn_8016AAD8(Struct_80021F3C* o);
    // The first player, or the second if o is the first, and whether o is the first
    Struct_80021F3C* fn_8016AB28(Struct_80021F3C* o);
    bool fn_8016AB94(Struct_80021F3C* o);
    // The least efficient machine whose efficiency is between low and high
    Struct_80021F3C* fn_8016ABD8(float high, float low);
    // The same, but only one that's by o (closer than dist) or the main one once it has stopped
    Struct_80021F3C* fn_8016ACE4(Struct_80021F3C* o, float high, float low, float dist);

    /* 0x28 */ Struct_80009A94<Struct_80026CAC> unk28;
    // Which of the machines is the main one (-1 for none)
    /* 0x38 */ int unk38;
    /* 0x3C */ Struct_80026CAC unk3C[2];
    // How many players it has, and how long until they swap
    /* 0x44 */ int unk44;
    /* 0x48 */ float unk48;
};

// Makes the machines' manager for o
Struct_8016A718* fn_8016A79C(Struct_80021F3C* o, Struct_80022270* data);
// The scripts' function: how efficient the machines are
int fn_8016AEA4(gmThread* a_thread);
// The scripts' function: the object of one of the two players (the ones the machines' manager
// keeps)
int fn_8016B160(gmThread* a_thread);
// Registers the scripts' functions for the machines' manager (on the game objects' type)
void fn_8016B2D4(gmMachine* a_machine);

#endif
