#ifndef GAME_UNK_800DB18C_H
#define GAME_UNK_800DB18C_H

#include "engine/objects/unk_80021BB0.h"

// The Tide Piper: The jellyfish's thrust part and its scripts' functions (unk_800DB18C.cpp).
// Placeholder names throughout.

class gmThread;
class gmMachine;
struct Struct_800DC068_Data;

// The jellyfish's thrust: a part that plays the object's thrust animation at the right speed, and
// makes the object's flying movement part speed up or slow down depending on how far through it is
class Struct_800DB18C : public Struct_8002CE84 {
public:
    Struct_800DB18C();
    virtual ~Struct_800DB18C();
    // Steps it on: scales the object and sets how fast its movement part speeds up
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // 0x800DC058
    virtual bool fn_vt40() { return true; }

    // Takes what it plays from the object's data
    void fn_800DB398(Struct_800DC068_Data* data);
    // Sets how far through the thrust animation it is, and how long that animation is and how far
    // through it is (-1 if there is none)
    void fn_800DB444(float time);
    float fn_800DB4CC();
    float fn_800DB55C();

    /* 0x28 */ char unk28;
    // The thrust animation's length (0 until it's known)
    /* 0x2C */ float unk2C;
    // The thrust animation's name, how far through it thrusting goes from and to, how fast the
    // movement part speeds up while thrusting and while not, and how the object is squashed
    /* 0x30 */ const char* unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ int unk50;
};

// Makes the jellyfish's thrust part for o from its data
Struct_800DB18C* fn_800DB2AC(Struct_80021F3C* o, Struct_800DC068_Data* data);

// The scripts' functions for the jellyfish
int fn_800DBA78(gmThread* a_thread);
int fn_800DBB3C(gmThread* a_thread);
int fn_800DBC00(gmThread* a_thread);
int fn_800DBD04(gmThread* a_thread);
int fn_800DBE08(gmThread* a_thread);
int fn_800DBF0C(gmThread* a_thread);
// Registers them
void fn_800DC010(gmMachine* a_machine);

#endif
