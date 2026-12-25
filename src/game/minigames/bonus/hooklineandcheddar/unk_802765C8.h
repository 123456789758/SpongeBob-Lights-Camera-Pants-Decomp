#ifndef GAME_UNK_802765C8_H
#define GAME_UNK_802765C8_H

#include "engine/objects/unk_80027A14.h"
#include "engine/util/unk_8009A140.h"

// Hook, Line & Cheddar: The line objects (type 0x87, unk_802765C8.cpp), whose mode part is in
// unk_80276FC0.cpp, with the line's settings. The names are made up.

class Struct_800A76D8;

// Two values: a range, or a pair of settings
struct Struct_802765C8_Range {
    /* 0x00 */ float unk0[2];
};

// A value for each of the eight directions
struct Struct_802765C8_Dirs {
    /* 0x00 */ float unk0[8];
};

// Three values: a speed, an acceleration and a damping
struct Struct_802765C8_Motion {
    /* 0x00 */ float unk0[3];
};

// How the line drops when a player lands on it
struct Struct_802765C8_Fall {
    /* 0x00 */ float unk0[6];
};

// How the line sways: the two speeds and how far it goes
struct Struct_802765C8_Wobble {
    /* 0x00 */ float unk0[4];
};

// What the line object is made from
struct Struct_802765C8_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ int unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ Struct_802765C8_Range unk8C;
    /* 0x94 */ Struct_802765C8_Range unk94;
    /* 0x9C */ Struct_802765C8_Range unk9C;
    /* 0xA4 */ Struct_802765C8_Motion unkA4;
    /* 0xB0 */ Struct_802765C8_Motion unkB0;
    /* 0xBC */ Struct_802765C8_Range unkBC;
    /* 0xC4 */ Struct_802765C8_Range unkC4;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ Struct_802765C8_Dirs unkD4;
    /* 0xF4 */ Struct_802765C8_Dirs unkF4;
    /* 0x114 */ Struct_802765C8_Fall unk114;
    /* 0x12C */ Struct_802765C8_Fall unk12C;
    /* 0x144 */ Struct_802765C8_Wobble unk144;
    /* 0x154 */ Struct_802765C8_Wobble unk154;
    /* 0x164 */ float unk164;
    /* 0x168 */ float unk168;
    /* 0x16C */ float unk16C;
    /* 0x170 */ Struct_802765C8_Range unk170;
    /* 0x178 */ float unk178;
    /* 0x17C */ Struct_802765C8_Motion unk17C;
    /* 0x188 */ Struct_802765C8_Motion unk188;
};

// A fishing line (type 0x87)
class Struct_802765C8 : public Struct_80027A14 {
public:
    Struct_802765C8(const Struct_80026CAC& h);
    virtual ~Struct_802765C8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x80276988
    // Its type
    virtual unsigned int fn_vt44() {
        return 0x87;
    }

    // The manager object's name
    /* 0x70 */ Struct_8009A2A8 unk70;
    // The lightning effect's resource (its index until it's loaded)
    /* 0x74 */ Struct_800A76D8* unk74;
    // Which kind of line it is
    /* 0x78 */ int unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    // The speeds and accelerations it reels in with, by how hard it was released
    /* 0x84 */ Struct_802765C8_Range unk84;
    /* 0x8C */ Struct_802765C8_Range unk8C;
    /* 0x94 */ Struct_802765C8_Range unk94;
    /* 0x9C */ Struct_802765C8_Motion unk9C;
    /* 0xA8 */ Struct_802765C8_Motion unkA8;
    /* 0xB4 */ Struct_802765C8_Range unkB4;
    /* 0xBC */ Struct_802765C8_Range unkBC;
    // How quickly the player steers it, and how quickly it slows
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    // The speed and reel rate in each of the eight directions
    /* 0xCC */ Struct_802765C8_Dirs unkCC;
    /* 0xEC */ Struct_802765C8_Dirs unkEC;
    /* 0x10C */ Struct_802765C8_Fall unk10C;
    /* 0x124 */ Struct_802765C8_Fall unk124;
    /* 0x13C */ Struct_802765C8_Wobble unk13C;
    /* 0x14C */ Struct_802765C8_Wobble unk14C;
    // How near a player must be to get on, to be caught and to be warned
    /* 0x15C */ float unk15C;
    /* 0x160 */ float unk160;
    /* 0x164 */ float unk164;
    /* 0x168 */ Struct_802765C8_Range unk168;
    /* 0x170 */ float unk170;
    /* 0x174 */ Struct_802765C8_Motion unk174;
    /* 0x180 */ Struct_802765C8_Motion unk180;
};

#endif
