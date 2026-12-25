#ifndef GAME_UNK_800D1A88_H
#define GAME_UNK_800D1A88_H

#include "engine/world/unk_80061BC0.h"
#include "engine/util/unk_8009A140.h"

// What makes the level (unk_800D1A88.cpp), and the page of a flash menu (unk_800D1BE8.cpp).
// Placeholder names throughout.

class gmMachine;
class Struct_8005DF84;
class Struct_8009F0C0;
class Struct_800CB2A0;

// What makes the level (the game's first system): makes the level's world, a Struct_800CB2A0
class Struct_800D1A88 : public Struct_80061BC0 {
public:
    Struct_800D1A88();
    virtual ~Struct_800D1A88();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual void fn_vt1C(bool b);
    // Makes the world
    virtual Struct_8005DF84* fn_vt2C();
};

// A page of a flash menu (an event handler for a page's XML): the page's output and input, which
// widget is active, and what command was given
class Struct_800D1BE8 {
public:
    Struct_800D1BE8();
    virtual ~Struct_800D1BE8();
    // 0x800C8C8C
    // Deletes it
    virtual void fn_vt0C() { delete this; }
    // Reads an event: the page's input (what widget and command it has); false if ...
    virtual int fn_vt10(Struct_8009F0C0** e);
    // 0x800C8CC4
    virtual int fn_vt14(const char* command) { return 0; }
    // What a menu made of pages does with an event (see Struct_800D35A0)
    virtual bool fn_vt18() = 0;
    virtual bool fn_vt1C() = 0;
    virtual bool fn_vt20() = 0;
    virtual bool fn_vt24();
    virtual bool fn_vt28();
    virtual bool fn_vt2C();
    // Sets the table of the messages' ids, and gives a message's id as text
    void fn_800D1E60(const unsigned int* ids);
    const char* fn_800D1E68(int i);

    /* 0x04 */ Struct_8009A2A8 unk4;
    /* 0x08 */ const unsigned int* unk8;
    /* 0x0C */ char unkC[0x10];
    /* 0x1C */ Struct_8009F0C0* unk1C;
    /* 0x20 */ Struct_8009F0C0* unk20;
    /* 0x24 */ Struct_8009F0C0* unk24;
    /* 0x28 */ Struct_8009A2A8 unk28;
    /* 0x2C */ int unk2C;
};

#endif
