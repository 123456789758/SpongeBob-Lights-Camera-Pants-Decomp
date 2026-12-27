#ifndef GAME_UNK_80127890_H
#define GAME_UNK_80127890_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"

// Surface Tension: The manager (unk_80127890.cpp): the manager's part, which makes the bubbles the
// players pop (the ones worth points, the bad ones and the explosions of bubbles), moves them
// about, tells the scripts when they expire or get hit, and keeps the tornado that stuns the
// players; what it's made from, and its scripts' functions. Placeholder names throughout.

class gmThread;
class gmMachine;

// A bubble's extra part (an object that goes with it, like its shadow or its ring) and the
// number the bubble has been counting
struct Struct_80127890_Extra {
    Struct_80127890_Extra(float f) {
        unk0 = 0;
        unk4 = 0;
        unk8 = f;
    }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
};

// A bubble the manager keeps: its object, which kind it is, what it's doing, how it's moving and
// turning, how long it's lived, and the extra part it has
struct Struct_80127890_Bubble {
    Struct_80127890_Bubble() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC.x = 0.0f;
        unkC.y = 0.0f;
        unkC.z = 0.0f;
        unk18.x = 0.0f;
        unk18.y = 0.0f;
        unk18.z = 0.0f;
        unk24 = 0.0f;
        unk28 = -1;
        unk2C = 0;
    }

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80007C74 unk18;
    /* 0x24 */ float unk24;
    /* 0x28 */ int unk28;
    /* 0x2C */ Struct_80127890_Extra* unk2C;
};

// What the data gives for each kind of bubble worth points: the name of the object it's made from,
// and what it does
struct Struct_80127890_Point {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

// What the data gives for each kind of bad bubble: the name of the object it's made from, how fast
// it drifts, how near a player has to be to set it off, how long and how hard it gets the player
// (for a mine, how long it chases and how hard it pushes), and how far a mine or zapper reaches
struct Struct_80127890_Bad {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
};

// What the manager's part is made from (the type's data, after what every object has)
struct Struct_8012792C_Data : public Struct_80022270 {
    /* 0x60 */ int unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ Struct_80127890_Point unk7C[5];
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ Struct_80127890_Bad unkDC[5];
    /* 0x154 */ float unk154;
    /* 0x158 */ float unk158;
    /* 0x15C */ const char* unk15C;
    /* 0x160 */ const char* unk160;
};

// The manager's part: the bubbles of each kind, the tornado, and how to tell the scripts
class Struct_80127890 : public Struct_8002CE84 {
public:
    Struct_80127890();
    virtual ~Struct_80127890();
    // Steps it on: moves the bubbles, and the tornado if it's there
    virtual void fn_vt2C(float dt);
    // Switches it on: finds where the tornado is to be
    virtual bool fn_vt14();
    // Releases it, with its bubbles
    virtual void fn_vt0C();

    // Adds a player's handle (up to four)
    void fn_80127D44(const Struct_80026CAC& player);
    // The player nearest to pos that can be hit (leaving out the one with the handle exclude)
    Struct_80021F3C* fn_80127D70(const Struct_80007C74& pos, Struct_80026CAC exclude);
    // Lets go of a bubble (with its object, if destroy)
    void fn_80127B8C(Struct_80127890_Bubble* b, bool destroy);
    // Moves the bubbles worth points, the bad ones and the tornado, in turn
    void fn_80127FCC(float dt);
    void fn_801296A4(float dt);
    void fn_8012A4B0(float dt);
    // Freezes or lets go the bubbles and the players
    void fn_freeze(int on);
    // Puts a bubble's extra part where the ground under it is
    void fn_8012ADA4(Struct_80127890_Bubble* b);
    // Makes a bubble worth points where the object name is, a bad one, and some bubbles bursting;
    // the first two give the name of the bubble's object ("" if it couldn't)
    Struct_8009A2A8 fn_8012B318(const char* name, int kind, int tag);
    Struct_8009A2A8 fn_8012B5D4(Struct_80007C74& pos, int kind);
    void fn_8012B888(int count, Struct_80007C74& pos, int kind, int tag,
                     Struct_80007C74* dir, float speed, float spin);
    // Pops the bubbles in a cone in front of a player (range, the cone's angle in degrees, and a
    // height to look from); what the popped ones were worth added up (-1 if none)
    int fn_8012BDB8(Struct_80021F3C* player, float range, float angle, float height);
    // The bubble nearest to pos (lower than height), and the bad bubble nearest to pos (within
    // dist)
    Struct_80021F3C* fn_8012D4A4(const Struct_80007C74& pos, float height);
    Struct_80021F3C* fn_8012D9D0(const Struct_80007C74& pos, float dist);
    // Whether pos is out of the box of the world's bubbles
    bool fn_8012DCE8(const Struct_80007C74& pos);
    // How many of the players (other than the one with the handle) are down the hole
    int fn_8012DE10(Struct_80026CAC hole, Struct_80026CAC exclude);
    // Lets go of every bubble (telling the scripts if tell)
    void fn_8012DEF8(bool tell);

    /* 0x28 */ int unk28;
    /* 0x2C */ Struct_80026CAC unk2C[4];
    /* 0x3C */ Struct_80127890_Point unk3C[5];
    /* 0x8C */ Struct_80127890_Bad unk8C[5];
    /* 0x104 */ Struct_80009A94<Struct_80127890_Bubble*> unk104;
    /* 0x114 */ Struct_80009A94<Struct_80127890_Bubble*> unk114;
    /* 0x124 */ Struct_80127890_Bubble* unk124;
    /* 0x128 */ Struct_80026CAC unk128;
    /* 0x12C */ int unk12C;
    /* 0x130 */ bool unk130;
    /* 0x134 */ float unk134;
    /* 0x138 */ float unk138;
    /* 0x13C */ float unk13C;
    /* 0x140 */ float unk140;
    /* 0x144 */ Struct_80007C74 unk144;
    /* 0x150 */ float unk150;
    /* 0x154 */ float unk154;
    /* 0x158 */ float unk158;
    /* 0x15C */ float unk15C;
    /* 0x160 */ float unk160;
    /* 0x164 */ float unk164;
    /* 0x168 */ const char* unk168;
    /* 0x16C */ const char* unk16C;
    /* 0x170 */ Struct_80007C74 unk170;
    /* 0x17C */ float unk17C;
    /* 0x180 */ float unk180;
    /* 0x184 */ float unk184;
    /* 0x188 */ float unk188;
    /* 0x18C */ float unk18C;
};

// Makes the manager's part for o from its data
Struct_80127890* fn_8012792C(Struct_80021F3C* o, Struct_8012792C_Data* data);

// The scripts' functions: adding the bubbles and the tornado, freezing the players, and clearing
int fn_8012E8F8(gmThread* a_thread);
int fn_8012EA68(gmThread* a_thread);
int fn_8012EBB0(gmThread* a_thread);
int fn_8012EDB0(gmThread* a_thread);
int fn_8012F010(gmThread* a_thread);
int fn_8012F16C(gmThread* a_thread);
int fn_8012F2F0(gmThread* a_thread);

// Registers the scripts' functions for the manager
void fn_8012F398(gmMachine* a_machine);

#endif
