#ifndef GAME_UNK_802AA654_H
#define GAME_UNK_802AA654_H

#include "engine/objects/unk_80027A14.h"

// Loot Scootin': The computer player that steers a carrier when no pad does (unk_802AA654.cpp). The
// names are made up.

class Struct_80263950;
class Struct_802695B0;

// A timer of one of the computer player's kinds of decision
struct Struct_802AA654 {
    Struct_802AA654();

    /* 0x00 */ float unk0;  // since when it has been undecided
    /* 0x04 */ int unk4;    // which half of its period it's in
    /* 0x08 */ bool unk8;   // what was decided
};

// The computer player
class Struct_802AA670 {
public:
    Struct_802AA670();
    virtual ~Struct_802AA670();

    void fn_802AA7FC();
    void fn_802AA90C(float dt);
    Struct_80021F3C* fn_802AA9A4() const;
    Struct_80263950* fn_802AA9F8() const;
    float fn_802AAA50() const;
    const Struct_80007C74* fn_802AAA58() const;
    bool fn_802AAA98() const;
    void fn_802AAAD8();
    float fn_802AACB8() const;
    void fn_802AACC8(Struct_802AA670* other);
    bool fn_802AACD4() const;
    void fn_802AACF4(float dt);
    bool fn_802AAF3C(float dt);
    void fn_802AB994();
    void fn_802ABA28(float dt);
    void fn_802ABB28(float dt);
    void fn_802ABDA0();
    void fn_802ABE8C(const Struct_80007C74* target);
    void fn_802ABFF4();
    void fn_802AC00C();
    const RwV3d* fn_802AC01C() const;
    void fn_802AC078(float dt);
    bool fn_802AC318(const Struct_80021F3C* o);
    bool fn_802ACABC(Struct_80021F3C* claw);
    void fn_802AD11C();
    float fn_802AD6A4() const;
    Struct_80007C74 fn_802AD714() const;
    bool fn_802AD794() const;
    Struct_80007C74 fn_802AD7F0();
    Struct_80007C74 fn_802AD914(float low, float high);
    bool fn_802ADBF8(const Struct_80007C74* p, float range);
    void fn_802ADCE0(int state);
    bool fn_802ADE70() const;
    bool fn_802ADE98(bool b, float chance) const;
    float fn_802ADEDC() const;
    bool fn_802ADF70(int kind, float dt, float period, float patience, float chance);
    void fn_802AE0E8(Struct_80026CAC h);

    /* 0x04 */ int unk4;    // what it's after (0 nothing, 1 ingots, 2 the chest)
    /* 0x08 */ int unk8;    // what it's avoiding (0 nothing, 1 the claw, 2 something thrown)
    /* 0x0C */ float unkC;  // when it next looks around
    /* 0x10 */ float unk10;  // when it next looks for an ingot
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;  // its time
    /* 0x20 */ float unk20;  // when it last gave way
    /* 0x24 */ float unk24;  // how long it's been after it
    /* 0x28 */ float unk28;  // how long it's been moving again
    /* 0x2C */ float unk2C;  // how much longer it stands balancing
    /* 0x30 */ bool unk30;   // balancing the stack
    /* 0x31 */ bool unk31;   // standing to balance it
    /* 0x34 */ int unk34;
    /* 0x38 */ Struct_80007C74 unk38;  // which way it wants to go
    /* 0x44 */ Struct_80007C74 unk44;  // which way it goes
    /* 0x50 */ Struct_80007C74 unk50;  // which way it dodges
    /* 0x5C */ float unk5C;            // how fast
    /* 0x60 */ Struct_80007C74 unk60;  // the ingot's place
    /* 0x6C */ bool unk6C;             // whether it has one
    /* 0x70 */ unsigned int unk70;
    /* 0x74 */ int unk74;  // what it presses (1 load, 2 unload)
    /* 0x78 */ int unk78;  // how many ingots it collects before going back
    /* 0x7C */ Struct_802AA654 unk7C[3];
    /* 0xA0 */ float unkA0;     // the stack's last lean
    /* 0xA4 */ float unkA4;     // the sum of the last leaning speeds
    /* 0xA8 */ float unkA8;     // and of the ones since the ring last came round
    /* 0xAC */ float unkAC[8];  // the last leaning speeds
    /* 0xCC */ int unkCC;       // where in the ring it is
    /* 0xD0 */ bool unkD0;      // whether it's only backing away
    /* 0xD4 */ Struct_80026CAC unkD4;  // the carrier
    /* 0xD8 */ float unkD8;            // how long before it starts
    /* 0xDC */ Struct_80009A94<Struct_80026CAC> unkDC;  // the other carriers
};

#endif
