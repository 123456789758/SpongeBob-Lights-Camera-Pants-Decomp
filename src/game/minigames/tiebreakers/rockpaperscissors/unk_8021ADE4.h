#ifndef GAME_UNK_8021ADE4_H
#define GAME_UNK_8021ADE4_H

#include "game/players/unk_800B608C.h"
#include "engine/util/unk_8009A140.h"

// Rock, Paper, Scissors: The player's object (type 0x79, unk_8021ADE4.cpp). The names are made up.

// What a player's object is made from
struct Struct_8021ADE4_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0xC4 - 0x60];
    /* 0xC4 */ const char* unkC4;  // the name of the manager's object
    /* 0xC8 */ float unkC8;        // how early it can strike
};

// A player's object (type 0x79)
class Struct_8021ADE4 : public Struct_800B73C8 {
public:
    Struct_8021ADE4(const Struct_80026CAC& h);
    virtual ~Struct_8021ADE4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x8021AF3C
    // Its type
    virtual unsigned int fn_vt44() { return 0x79; }

    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ float unk84;
};

#endif
