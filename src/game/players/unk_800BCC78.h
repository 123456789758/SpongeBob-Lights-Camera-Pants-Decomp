#ifndef GAME_UNK_800BCC78_H
#define GAME_UNK_800BCC78_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/animation/unk_8001C9D4.h"
#include <string.h>

// The mode part of the second player object type: a creature that stands about, or patrols from
// waypoint to waypoint of a grid by name, avoiding things in its way, with idle, walk, run and turn
// animations picked by how fast it's going. The names are made up.

class gmMachine;

class Struct_800331EC;

// A direction around the creature: which way it is, how close it is to the way to its target, how
// far it's clear, and whether it's clear all the way
struct Struct_800BCC78 {
    Struct_800BCC78();
    // Sets which way it is (the name is ours: it's only used when they're laid out)
    void fn_setDirection(Struct_80007C74 dir) { unk0 = dir; }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ bool unk14;
};

// What the part's made from (the object's data)
struct Struct_800BCD0C_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x1C];
    // The name of the waypoint grid it patrols, how far it avoids things and how wide the beam
    // it looks for them with is
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
};

// A name kept in place, empty unless it's given one. The class's form is a guess and the names are
// ours: only the constructor uses it, and it serves to make the constructor as big as the original's
struct Struct_800BE6B4_Name {
    Struct_800BE6B4_Name(const char* name = 0) { fn_set(name); }
    void fn_set(const char* name) {
        if (name != 0) {
            strcpy(unk0, name);
        } else {
            fn_clear();
        }
    }
    void fn_clear() { unk0[0] = 0; }

    /* 0x00 */ char unk0[0x80];
};

class Struct_800BE6B4 : public Struct_8002CE84 {
public:
    Struct_800BE6B4();
    virtual ~Struct_800BE6B4();
    // Steps it on by dt: moves it about and plays the animation for how fast it's going
    virtual void fn_vt2C(float dt);
    // Gives the object's animation part its blender
    virtual bool fn_vt14();
    // Sets a property from text: its state, the grid it patrols, how far it avoids things
    virtual int fn_vt38(const char* name, const char* value);
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Changes its state (0 normal, 1 patrol)
    void fn_800BD134(int state);
    // Looks ahead for things in its way and turns away from them
    void fn_800BD1D0();
    // Picks the next waypoint when it gets to one, and goes on
    void fn_800BD8E4();
    // Picks the animation for how fast it's going
    void fn_800BDA38();
    // Sends it to the place it was told to go
    void fn_800BDD84(Struct_800331EC* mover);
    // Avoids the things in the way: steers away
    void fn_800BDDD8(Struct_800331EC* mover);
    void fn_layOutDirections();
    // Names the animations
    static void fn_800BDCEC(void* user);

    // Its state, and the name of the grid it patrols
    /* 0x28 */ int unk28;
    /* 0x2C */ Struct_800BE6B4_Name unk2C;
    // Where it's going, and where it was going before it turned away from something
    /* 0xAC */ Struct_80007C74 unkAC;
    /* 0xB8 */ Struct_80007C74 unkB8;
    // Which waypoint it's going to, and whether it's turned away from something
    /* 0xC4 */ int unkC4;
    /* 0xC8 */ bool unkC8;
    // How far it avoids things, and how wide a beam it looks for them with
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ Struct_8001CAB8 unkD4;
    // The directions around it that it looks in
    /* 0x1AC */ Struct_800BCC78 unk1AC[16];
    // Where it was going before it was steered, and whether it was
    /* 0x32C */ Struct_80007C74 unk32C;
    /* 0x338 */ bool unk338;
    /* 0x33C */ Struct_8001C9D4 unk33C[4];
};

// Makes the mode part for o from its data
Struct_8002CE84* fn_800BCD0C(Struct_80021F3C* o, Struct_80022270* data);
#endif
