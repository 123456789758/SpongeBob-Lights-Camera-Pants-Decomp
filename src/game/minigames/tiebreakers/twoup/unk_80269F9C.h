#ifndef GAME_UNK_80269F9C_H
#define GAME_UNK_80269F9C_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"
#include "game/players/unk_800BE874.h"

// Two Up: The player object (unk_80269F9C.cpp). Placeholder names throughout.

// What the player object is made from: its data and the name of the manager's object
struct Struct_80269F9C_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;
};

// The player object (type 0x7B): it makes the player part and remembers the manager's name
class Struct_80269F9C : public Struct_800B73C8 {
public:
    Struct_80269F9C(const Struct_80026CAC& h);
    virtual ~Struct_80269F9C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // Its type
    virtual unsigned int fn_vt44();

    /* 0x80 */ Struct_8009A2A8 unk80;
};

#endif
