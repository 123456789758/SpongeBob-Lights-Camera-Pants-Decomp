#ifndef GAME_UNK_800C4A4C_H
#define GAME_UNK_800C4A4C_H

#include "engine/unk_types.h"

// What a rope part (unk_800C2C64.cpp) keeps about the climber on its rope: how far down it is,
// which way it swings and how fast. Placeholder names throughout.

class Struct_800C2C64;

class Struct_800C4A4C {
public:
    Struct_800C4A4C(Struct_800C2C64* owner);

    // Moves the climber on by dt: the player's stick moves it along the rope and swings it
    void fn_800C4AE8(float dt);
    // The direction the rope hangs in (with the sideways swing added if lateral)
    Struct_80007C74 fn_800C50FC(bool lateral) const;

    void fn_800C4FEC(float v);
    void fn_800C4FF4(float v);
    void fn_800C4FFC(float v);
    void fn_800C5004(const Struct_80007C74* v);
    void fn_800C5020(const Struct_80007C74* v);
    // Sets how far down the rope it can go (and how far down it can't go), and how far down it is
    void fn_800C503C(float v);
    void fn_800C5074(float v);
    float fn_800C50AC() const;
    void fn_800C50B4(float v);
    // How far it's moved since the last step
    float fn_800C50EC() const;
    // How hard the stick is pushed sideways
    float fn_800C5320() const;
    // Gets it swinging at the given speed
    void fn_800C5328(float duration, float speed);
    bool fn_800C5344() const;
    // Which way it's swinging (1, -1 or 0)
    int fn_800C534C() const;
    float fn_800C5378() const;
    void fn_800C5380(float v);

    /* 0x00 */ Struct_800C2C64* unk0;
    // How fast the stick moves it along the rope, how fast the swing slows down, and its swing's
    // friction
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    // Where the rope hangs from, and where the player's place is
    /* 0x10 */ Struct_80007C74 unk10;
    /* 0x1C */ Struct_80007C74 unk1C;
    // How far down the rope it can go, how far down it is, and where it was
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    // The swing's angle (and where it was), speed and its push
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    // Where its end was
    /* 0x44 */ Struct_80007C74 unk44;
    // The sideways push and how hard the stick is pushed sideways
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    // Whether it's been knocked and sent swinging, for how long, how long it's been, and how fast
    /* 0x58 */ bool unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;
    /* 0x64 */ float unk64;
};

#endif
