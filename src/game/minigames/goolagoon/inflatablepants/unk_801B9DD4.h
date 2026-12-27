#ifndef GAME_UNK_801B9DD4_H
#define GAME_UNK_801B9DD4_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801B9994.h"

// Inflatable Pants: What steers the inflating character when no pad does (unk_801B9DD4.cpp): it
// picks the way through each of the level's gates, pumps and lets air out to reach it, and keeps
// off the ground and the things in the way. Placeholder names throughout.

class Struct_801B8A2C;
class Struct_801BCA70;
class Struct_801C0A78;

// A hole through a gate: its middle, and how far above it the top and bottom are
struct Struct_801BC760_Point {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ Struct_80026CAC unk14;  // its object
};

// The top or bottom of a hole
Struct_80007C74 fn_801BC760(const Struct_801BC760_Point* p, float f);

// A gate of the level (a net of unk_801BCAB8.cpp)
struct Struct_801BC324_Gate {
    /* 0x00 */ Struct_80007C74 unk0;  // where it is
    /* 0x0C */ float unkC;            // the gap between its pieces
    /* 0x10 */ float unk10;           // its height over the ground
    /* 0x14 */ Struct_80009A94<Struct_801BC760_Point> unk14;  // its holes
    /* 0x24 */ Struct_80026CAC unk24;  // its object
    /* 0x28 */ Struct_80026CAC unk28;  // its counter
    /* 0x2C */ bool unk2C;             // whether it's shown

    // How many holes it has
    unsigned int fn_count() const { return unk14.unk4; }
};

// Where it's heading
struct Struct_801BC324_Target {
    Struct_801BC324_Target() : unk0(0), unk4(0.0f, 0.0f, 0.0f), unk10(false), unk14(0) {}
    ~Struct_801BC324_Target() {}
    // Heads for p
    void fn_set(const Struct_80007C74& p) {
        unk0 = 1;
        unk4 = p;
    }

    /* 0x00 */ int unk0;  // whether there's a way
    /* 0x04 */ Struct_80007C74 unk4;
    /* 0x10 */ bool unk10;  // whether it has given up on the next gate
    /* 0x14 */ Struct_801BC324_Gate* unk14;
};

class Struct_801B9DD4 {
public:
    Struct_801B9DD4();
    // 0x801BCA70
    virtual ~Struct_801B9DD4() {
    }

    // Sets the object it steers
    void fn_801B9EC4(const Struct_80026CAC* h);
    // Starts steering
    void fn_801B9ED0();
    void fn_801B9EF4(int state);
    // Lets go of the controls
    void fn_801B9F24();
    // Steps it on by dt, setting the controls
    void fn_801B9F40(float dt);
    // Whether there's no gate within f across
    bool fn_801BA270(float f);
    // Whether the wall is far enough away
    bool fn_wallFar();
    void fn_801BA334();
    void fn_801BA358();
    void fn_801BA370(float dt);
    // Pumps, unless it's full enough already
    void fn_801BA3B4(int a, int b);
    // Keeps off the things in the way
    void fn_801BA480(float dt);
    // Sets the controls
    void fn_801BA7E8(float dt);
    void fn_801BAEB0(float x, float y);
    // Heads for the target
    void fn_801BAEBC();
    void fn_801BB1CC(const Struct_80007C74* pos, Struct_80007C74* target);
    void fn_801BB9E8(const Struct_80007C74* pos, const Struct_80007C74* target);
    // Backs off
    void fn_801BBC78();
    // Whether the hole it's heading for has been given up on
    bool fn_801BBC94();
    // Where it will be in t seconds
    Struct_80007C74 fn_801BBCB0(float t);
    // Picks where to head next
    void fn_801BBD98();
    void fn_801BC1CC();
    bool fn_801BC1D0();
    void fn_801BC1D8();
    void fn_801BC1F8(const Struct_801BC324_Target* t);
    // Where it is
    Struct_80007C74 fn_801BC2A0();
    void fn_801BC2DC(Struct_801C0A78* other);
    // The hole of gate to head for from `from`
    Struct_801BC324_Target fn_801BC324(const Struct_80007C74& from, Struct_801BC324_Gate* gate);
    // The next gate (0 if none), and its index
    Struct_801BC324_Gate* fn_801BC7A4(int* index);
    // Whether it slips up, or gets it right, this time
    bool fn_801BC8A0();
    bool fn_801BC8C8();
    // How good it is (0 to 1)
    float fn_801BC8F0();
    Struct_801BCA70* fn_801BC950();
    Struct_801B8A2C* fn_801BC978() const;
    Struct_801C0A78* fn_801BC9CC() const;

    /* 0x04 */ int unk4;  // the state
    /* 0x08 */ Struct_801BC324_Target unk8;
    /* 0x20 */ bool unk20;  // whether it has a target
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ bool unk2C;  // whether the ground is close below
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ bool unk40;  // whether it watches the walls
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ Struct_80026CAC unk50;
    /* 0x54 */ bool unk54;   // whether to pump
    /* 0x55 */ bool unk55;   // whether to let air out
    /* 0x58 */ float unk58;  // the stick it wants
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;  // the stick
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ Struct_80007C74 unk6C;
    /* 0x78 */ bool unk78;
    /* 0x79 */ bool unk79;  // whether something was in the way
    /* 0x7C */ float unk7C;
    /* 0x80 */ Struct_80007C74 unk80;  // the way to the target when it was picked
    /* 0x8C */ int unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;  // how much longer it backs off
    /* 0x98 */ int unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ Struct_80026CAC unkA4;  // the object it steers
};

#endif
