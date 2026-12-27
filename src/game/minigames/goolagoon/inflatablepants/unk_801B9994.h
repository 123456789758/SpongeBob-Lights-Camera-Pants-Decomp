#ifndef GAME_UNK_801B9994_H
#define GAME_UNK_801B9994_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"

// Inflatable Pants: An amount of air in something that's pumped up (unk_801B9994.cpp): it's added
// to, follows with a delay, leaks, is let out at a rate the input sets, and turns round with how
// full it is. Placeholder names throughout.

// What it's set up with
struct Struct_801B9994_Params {
    /* 0x00 */ float unk0;   // how fast pumped air goes in
    /* 0x04 */ float unk4;   // how fast it loses air by itself
    /* 0x08 */ float unk8;   // how fast it goes down when it's let out,
    /* 0x0C */ float unkC;   // and how much faster the more comes out
    /* 0x10 */ float unk10;  // how hard air comes out when nearly empty,
    /* 0x14 */ float unk14;  // and how much harder when full
    /* 0x18 */ float unk18;  // the most it holds
    /* 0x1C */ float unk1C;  // the least it starts with
    /* 0x20 */ float unk20;  // how far ahead of it what's shown gets
    /* 0x24 */ float unk24;  // how fast what's shown follows
    /* 0x28 */ float unk28;  // how much of pumped air shows at once
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;  // how fast it turns (degrees a second)
};

class Struct_801B9994 {
public:
    Struct_801B9994();
    virtual ~Struct_801B9994();
    // Empties it
    void fn_801B9A3C();
    // Steps it on by dt
    void fn_801B9A64(float dt);
    float fn_801B9CE0() const;
    // How hard air comes out when it's this full
    float fn_801B9CE8(float fill) const;
    // How fast it leaks
    float fn_801B9CF8() const;
    float fn_801B9D34() const;
    float fn_801B9D3C() const;
    // Pumps f more in
    void fn_801B9D44(float f);
    // How much there is
    float fn_amount() const { return unk8; }
    float fn_801B9D54() const;
    float fn_801B9D5C(float f) const;
    // How full it is, and how full it looks (0 to 1)
    float fn_801B9D68() const;
    float fn_801B9D94() const;
    float fn_801B9DA4() const;
    // Fills it to f of the least it starts with
    void fn_801B9DAC(float f);
    // How hard air is coming out
    float fn_801B9DC4() const;
    // Sets how far it's being let out
    void fn_801B9DCC(float f);

    /* 0x04 */ float unk4;  // the air still going in
    /* 0x08 */ float unk8;  // how much there is
    /* 0x0C */ float unkC;  // how much shows
    /* 0x10 */ float unk10;  // how far it's being let out
    /* 0x14 */ float unk14;  // how hard it's coming out
    /* 0x18 */ float unk18;  // how far it has turned
    /* 0x1C */ bool unk1C;  // whether it's full enough
    /* 0x20 */ Struct_80026CAC unk20;
    /* 0x24 */ Struct_801B9994_Params unk24;
};

#endif
