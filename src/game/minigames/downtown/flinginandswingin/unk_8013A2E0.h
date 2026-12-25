#ifndef GAME_UNK_8013A2E0_H
#define GAME_UNK_8013A2E0_H

#include "engine/objects/unk_80027A14.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/util/unk_8009A140.h"

// Flingin' & Swingin': The object that names the anchors a line runs between (unk_8013A2E0.cpp):
// the object of type 0x45, and what it's made from. Placeholder names throughout.

// What the object below is made from: the names it picks from, and the numbers that go with them
struct Struct_8013A2E0_Data : public Struct_80027AC4 {
    /* 0x78 */ const char* unk78;
    /* 0x7C */ float unk7C[26];
    /* 0xE4 */ const char* unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ const char* unkF4;
    /* 0xF8 */ const char* unkF8;
};

// The object (type 0x45) that picks one of the names it's given at random when it's loaded, and
// finds the object that has it
class Struct_8013A2E0 : public Struct_80027A14 {
public:
    Struct_8013A2E0(const Struct_80026CAC& h);
    virtual ~Struct_8013A2E0();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x8013A624
    // Its type
    virtual unsigned int fn_vt44() { return 0x45; }

    // The names it picks from
    /* 0x70 */ Struct_8004C728 unk70;
    /* 0x80 */ float unk80;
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
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ Struct_8009A2A8 unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ Struct_8009A2A8 unkF8;
    /* 0xFC */ Struct_8009A2A8 unkFC;
    // The object it finds
    /* 0x100 */ Struct_80026CAC unk100;
};

#endif
