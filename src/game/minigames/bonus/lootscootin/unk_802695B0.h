#ifndef GAME_UNK_802695B0_H
#define GAME_UNK_802695B0_H

// Loot Scootin': The ingot carrier's script functions and object type (unk_802695B0.cpp). The names
// are made up.

#include "game/players/unk_800B608C.h"

class gmMachine;
class Struct_80263950;

// The ingot carrier's object type (type 0x82)
class Struct_802695B0 : public Struct_800B73C8 {
public:
    Struct_802695B0(const Struct_80026CAC& h);
    virtual ~Struct_802695B0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt28();
    // Finds the arm bones
    virtual void fn_vt10();
    // 0x80269F94
    // The ingot carrier's object type
    virtual unsigned int fn_vt44() {
        return 0x82;
    }

    Struct_80263950* fn_80269728() const;
    // Poses the arms
    void fn_80269A70();
    // Turns an arm so its end is offset to the side
    void fn_80269B60(const Struct_80009A94<int>* arm, float offset, float* angle);
    // Turns an arm about its first bone, or about a point
    void fn_80269D30(const Struct_80009A94<int>* arm, float angle);
    void fn_80269DA8(const Struct_80009A94<int>* arm, const Struct_80007C74& pivot, float angle);

    /* 0x80 */ float unk80;  // the lean of the bottom ingot
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;  // the width of an ingot
    /* 0x90 */ bool unk90;   // whether the arms are posed this frame
    /* 0x94 */ int unk94;    // the hands' bones
    /* 0x98 */ int unk98;
    /* 0x9C */ Struct_80009A94<int> unk9C[2];  // the arms' bones
};

// This one is defined in unk_80263950.cpp.
// Registers the scripts' functions for it
void fn_80269010(gmMachine* m);

#endif
