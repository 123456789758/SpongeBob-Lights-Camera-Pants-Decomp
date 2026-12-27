#ifndef GAME_UNK_80210378_H
#define GAME_UNK_80210378_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80007BC8.h"

class gmMachine;
struct Struct_80024768;

// Floor It: The race director's part (unk_80210378.cpp): it keeps the racers' places, laps and
// times on a track of nodes. The names are made up.

// What the race director's made from
struct Struct_802103FC_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;  // its script
    /* 0x64 */ float unk64;  // how long wrong way before it's said
};

// A racer's place in the race
struct Struct_80212CFC {
    // 0x80212CFC
    // Makes a racer's record, with a random offset from the nodes
    Struct_80212CFC() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        unk10 = 0;
        unk14 = 0;
        unk1C = fn_pickLane();
        unk18 = fn_randRange(0.0f, 100.0f);
        unk20 = 0.0f;
        unk24 = 0.0f;
        unk28 = false;
    }
    // Picks how far to the side of the nodes it keeps
    float fn_pickLane() { return unk1C = fn_randRange(-1.5f, 1.5f); }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;  // laps done
    /* 0x08 */ int unk8;  // the most laps done
    /* 0x0C */ int unkC;  // its place
    /* 0x10 */ int unk10;  // the node it's after
    /* 0x14 */ int unk14;  // which way it's going
    /* 0x18 */ float unk18;  // its time
    /* 0x1C */ float unk1C;  // how far to the side it keeps
    /* 0x20 */ float unk20;  // how far it's got
    /* 0x24 */ float unk24;  // how long it's been going the wrong way
    /* 0x28 */ bool unk28;
};

// The race director: the director object's mode part
class Struct_802103FC : public Struct_8002CE84 {
public:
    Struct_802103FC();
    virtual ~Struct_802103FC();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // The object it's a part of
    Struct_80021F3C* fn_object() const { return Struct_80023F8C::unk4; }

    // Adds a racer
    void fn_80210540(const Struct_80026CAC& h);
    // The i'th racer's object (0 if there's none)
    Struct_80021F3C* fn_8021056C(int i);
    // Loads the track's nodes and puts the racers on its start places
    void fn_802105FC(const char* track);
    // Works out where each racer is along the track
    void fn_80210BCC(float dt);
    // Works out the racers' places
    void fn_80211300();
    // The way a computer racer should steer, and how far to the side of the node it is
    bool fn_80211860(Struct_80021F3C* who, Struct_80007C74* dir, float* side);
    // Calls a function of its script about a racer
    void fn_8021201C(const char* name, Struct_80021F3C* who);
    void fn_802122DC(const char* name, Struct_80021F3C* who, int v);
    void fn_802125DC(const char* name, Struct_80021F3C* who, float t);

    /* 0x28 */ int unk28;  // how many racers
    /* 0x2C */ int unk2C;  // how many have finished
    /* 0x30 */ Struct_80212CFC unk30[5];
    /* 0x10C */ float unk10C;  // how long wrong way before it's said
    /* 0x110 */ Struct_80009A94<Struct_80007BC8> unk110;  // the track's nodes
    /* 0x120 */ int unk120;  // how many laps
};

// Makes a race director for o
Struct_802103FC* fn_802103FC(Struct_80021F3C* o, Struct_802103FC_Data* data);
// Registers the race director's script functions
void fn_80212CB4(gmMachine* m);

#endif
