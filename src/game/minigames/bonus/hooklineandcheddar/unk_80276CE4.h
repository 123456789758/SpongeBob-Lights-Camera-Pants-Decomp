#ifndef GAME_UNK_80276CE4_H
#define GAME_UNK_80276CE4_H

#include "engine/util/unk_8009A140.h"
#include "game/players/unk_800B608C.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802765C8.h"

// Hook, Line & Cheddar: The player object (type 0x86, unk_80276CE4.cpp). The names are made up.

// What the line game's player is made from
struct Struct_80276CE4_Data : public Struct_80027AC4 {
    /* 0x78 */ char unk78[0x4C];
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ const char* unk100;
    /* 0x104 */ const char* unk104;
    /* 0x108 */ const char* unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ Struct_802765C8_Range unk110;
    /* 0x118 */ Struct_802765C8_Range unk118;
    /* 0x120 */ Struct_802765C8_Range unk120;
    /* 0x128 */ Struct_802765C8_Range unk128;
};

// Two bone names
struct Struct_80276CE4_Names {
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
};

// The line game's player (type 0x86)
class Struct_80276CE4 : public Struct_800B73C8 {
public:
    Struct_80276CE4(const Struct_80026CAC& h);
    virtual ~Struct_80276CE4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x80276FA8
    // Its type
    virtual unsigned int fn_vt44() {
        return 0x86;
    }

    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ Struct_80276CE4_Names unkBC;
    /* 0xC4 */ Struct_8009A2A8 unkC4;
    /* 0xC8 */ Struct_8009A2A8 unkC8;
    /* 0xCC */ float unkCC;
    // How long the computer keeps to each kind of choice, and to a paddle
    /* 0xD0 */ Struct_802765C8_Range unkD0[3];
    /* 0xE8 */ Struct_802765C8_Range unkE8;
};

#endif
