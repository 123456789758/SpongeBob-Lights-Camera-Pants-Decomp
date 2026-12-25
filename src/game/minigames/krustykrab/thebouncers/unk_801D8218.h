#ifndef GAME_UNK_801D8218_H
#define GAME_UNK_801D8218_H

#include "game/players/unk_800B608C.h"
#include "game/players/unk_800BE874.h"
#include "engine/util/unk_8009A140.h"

// The Bouncers: The tray players' objects (unk_801D8218.cpp). Placeholder names throughout.

// What a tray player's object is made from, after the player part's data
struct Struct_801D8218_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the path's name
    /* 0xC8 */ int unkC8;
    /* 0xCC */ const char* unkCC;  // the tray's name
    /* 0xD0 */ const char* unkD0;  // the bone the tray goes on
    /* 0xD4 */ float unkD4[2];
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
};

// A tray player's object (type 103)
class Struct_801D8218 : public Struct_800B73C8 {
public:
    Struct_801D8218(const Struct_80026CAC& h);
    virtual ~Struct_801D8218();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();

    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ int unk84;
    /* 0x88 */ Struct_8009A2A8 unk88;
    /* 0x8C */ Struct_8009A2A8 unk8C;
    /* 0x90 */ float unk90[2];
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
};

#endif
