#ifndef GAME_UNK_8013A068_H
#define GAME_UNK_8013A068_H

#include "engine/util/unk_8009A140.h"
#include "game/players/unk_800B608C.h"

// Flingin' & Swingin': The player's object (unk_8013A068.cpp): the object of type 0x44, and what
// it's made from. Placeholder names throughout.

// What the player object is made from: the names of the line and the connection, the effects'
// names and the numbers that go with them (the rest of the player's data follows the base's)
struct Struct_8013A068_Data : public Struct_80027AC4 {
    // The data its part reads comes first
    /* 0x78 */ char unk78[0x4C];
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ const char* unkC8;
    /* 0xCC */ int unkCC;
    /* 0xD0 */ int unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ int unkE0;
    /* 0xE4 */ int unkE4;
    /* 0xE8 */ int unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ const char* unkF4;
    /* 0xF8 */ const char* unkF8;
    /* 0xFC */ const char* unkFC;
};

// The player's object (type 0x44): it keeps its line, connection and effects (by name) and makes its
// part from them
class Struct_8013A068 : public Struct_800B73C8 {
public:
    Struct_8013A068(const Struct_80026CAC& h);
    virtual ~Struct_8013A068();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x8013A2C8
    // Its type
    virtual unsigned int fn_vt44() { return 0x44; }

    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ Struct_8009A2A8 unk84;
    /* 0x88 */ int unk88;
    /* 0x8C */ int unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ int unk9C;
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ Struct_8009A2A8 unkB0;
    /* 0xB4 */ Struct_8009A2A8 unkB4;
    /* 0xB8 */ Struct_8009A2A8 unkB8;
};

#endif
