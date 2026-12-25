#ifndef GAME_UNK_8019023C_H
#define GAME_UNK_8019023C_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"

// Rope Burn: The winch's rope (unk_8019023C.cpp): the part of a winch object that turns its drum,
// swings the rope and draws it, with the scripts' functions for it. Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_800A76D8;
class Struct_80042090;
struct Struct_8018D558_Data;

class Struct_8019023C : public Struct_8002CE84 {
public:
    // (inlined in the factory: it has no address of its own)
    Struct_8019023C() : Struct_8002CE84(0, 4, 0) {
        unk30 = 0;
        unk34 = 0.0f;
        unk38 = 2.0f;
        unk3C = 1.0f;
        unk40 = 1.0f;
        unk44 = 0.1f;
        unk48 = 0.1f;
        unk4C = 0.25f;
        unk50.x = 0.0f;
        unk50.y = 0.0f;
        unk50.z = 0.0f;
        unk5C = 0.0f;
        unk60 = 0.0f;
        unk64 = 0.0f;
        unk68 = 0.0f;
        unk6C = 15.0f;
    }
    virtual ~Struct_8019023C();
    // Releases it
    virtual void fn_vt0C();
    // Finds the rope's effect
    virtual bool fn_vt14();
    // Lets go of the effect
    virtual void fn_vt18();
    // Turns the drum and swings the rope
    virtual void fn_vt2C(float dt);

    // Where the end of the rope is
    void fn_801909F8(Struct_80007C74* out);
    // Starts and stops the drum
    void fn_80190A9C();
    void fn_80190AA8();

    /* 0x28 */ float unk28;  // the rope's length
    /* 0x2C */ const char* unk2C;  // the effect's name
    /* 0x30 */ Struct_800A76D8* unk30;
    /* 0x34 */ float unk34;  // how far the rope's texture has scrolled
    /* 0x38 */ float unk38;  // the drum's top speed
    /* 0x3C */ float unk3C;  // how fast it speeds up
    /* 0x40 */ float unk40;  // the drum's radius
    /* 0x44 */ float unk44;  // how far the rope swings
    /* 0x48 */ float unk48;  // how fast it swings
    /* 0x4C */ float unk4C;  // how far along the rope is
    /* 0x50 */ Struct_80007C74 unk50;  // where the climber is
    /* 0x5C */ float unk5C;  // the speed now
    /* 0x60 */ float unk60;  // the speed wanted
    /* 0x64 */ float unk64;  // the drum's turn
    /* 0x68 */ float unk68;  // the swing
    /* 0x6C */ float unk6C;  // how much of the rope is drawn
};

// Makes a winch part for an object from its data
Struct_8019023C* fn_801902A4(Struct_80021F3C* o, Struct_8018D558_Data* data);
// Draws the rope (called before the object is drawn)
void fn_80190434(Struct_80042090* render);
// The scripts' functions: the rope's x, and how much of it is drawn
int fn_80190AB4(gmThread* a_thread);
int fn_80190BC0(gmThread* a_thread);
// Registers the scripts' functions for winches
void fn_80190CD0(gmMachine* a_machine);

#endif
