#ifndef GAME_UNK_800FCFA0_H
#define GAME_UNK_800FCFA0_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/players/unk_800B608C.h"
#include "game/minigames/bonus/tetheredandweathered/unk_800F6150.h"

// Tethered & Weathered: The tightrope walker's object (unk_800FCFA0.cpp): the object of type 0x3A
// the walker is made as, which finds the rope it hangs from and the walker it faces when it starts.
// Placeholder names throughout.

class Struct_800F6150;

// Moves *value towards target by at most step (true once it's there)
bool fn_800FCFA0(float* value, float target, float step);

// What the walker is made from: its data's own part, after what every object's has
struct Struct_800FD148_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x64];
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ int unkC8;
    /* 0xCC */ const char* unkCC;
    /* 0xD0 */ const char* unkD0;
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
};

// The walker: it keeps the name of the rope it hangs from (the numbered one), the number it pairs
// with the other walker by, the names of the rope's handle and of what it's attached to, and the
// other walker's handle
class Struct_800FCFFC : public Struct_800B73C8 {
public:
    Struct_800FCFFC(const Struct_80026CAC& h);
    virtual ~Struct_800FCFFC();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    // Finds the rope and the other walker, and sets the rope up
    virtual void fn_vt0C();
    // 0x800FD4C4
    // Its type
    virtual unsigned int fn_vt44() { return 0x3A; }

    /* 0x80 */ Struct_8009A2A8 unk80;
    /* 0x84 */ int unk84;
    /* 0x88 */ Struct_8009A2A8 unk88;
    /* 0x8C */ Struct_8009A2A8 unk8C;
    /* 0x90 */ Struct_80026CAC unk90;
    /* 0x94 */ Struct_80026CAC unk94;
};

#endif
