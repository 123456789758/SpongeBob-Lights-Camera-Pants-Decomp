#ifndef GAME_UNK_802769A0_H
#define GAME_UNK_802769A0_H

#include "engine/objects/unk_80027A14.h"
#include "engine/sound/unk_80047788.h"
#include "engine/util/unk_8009A140.h"
#include "game/minigames/bonus/hooklineandcheddar/unk_802765C8.h"

// Hook, Line & Cheddar: The line manager object (type 0x85, unk_802769A0.cpp). The names are made
// up.

// What the line manager object is made from
struct Struct_802769A0_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ const char* unk7C;
    /* 0x80 */ const char* unk80;
    /* 0x84 */ const char* unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ Struct_80007C74 unkA0;
    /* 0xAC */ Struct_802765C8_Range unkAC;
    /* 0xB4 */ Struct_802765C8_Range unkB4;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
};

// The line manager (type 0x85)
class Struct_802769A0 : public Struct_80027A14 {
public:
    Struct_802769A0(const Struct_80026CAC& h);
    virtual ~Struct_802769A0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x80276CDC
    // Its type
    virtual unsigned int fn_vt44() {
        return 0x85;
    }

    // A random one of the line names
    Struct_8009A2A8 fn_80276C68();

    // The camera's name
    /* 0x70 */ Struct_8009A2A8 unk70;
    // The names of the lines of each kind
    /* 0x74 */ Struct_8004C728 unk74;
    /* 0x84 */ Struct_8004C728 unk84;
    /* 0x94 */ Struct_8004C728 unk94;
    // The corners of the play area on the screen
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    // The nearest and farthest depth of the lines
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    // The size of a player
    /* 0xBC */ Struct_80007C74 unkBC;
    /* 0xC8 */ Struct_802765C8_Range unkC8;
    /* 0xD0 */ Struct_802765C8_Range unkD0;
    // How fast the sea mines sink, where they appear and leave, and how near they explode
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
};

#endif
