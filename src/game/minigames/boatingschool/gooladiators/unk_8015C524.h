#ifndef GAME_UNK_8015C524_H
#define GAME_UNK_8015C524_H

#include "engine/objects/unk_80021BB0.h"

// Goo-ladiators: The goo part that goes with the objects of type 0x4B (unk_8015C524.cpp). The names
// are made up.

class gmMachine;
class Struct_8016B468;
struct Struct_8015CA78_Data;

// The part that goes with an object of type 0x4B: it shows or hides the render part of the object
// it is made for, and starts and times the 0x4E object it points at (the objects of type 0x4E
// under it with the same name)
class Struct_8015C524 : public Struct_8002CE84 {
public:
    // (inlined into the maker; it has no address of its own)
    Struct_8015C524() : Struct_8002CE84(0, 4, 0) {
        // NON-MATCHING: first draft
        unk28.unk0 = 0;
        unk2C = 0.33f;
        unk34 = 0.33f;
        unk3C = 0.33f;
        unk30 = 0.5f;
        unk38 = 0.5f;
        unk40 = 0;
    }
    virtual ~Struct_8015C524();
    // Does nothing
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // Clears the numbers it keeps while it's off
    void fn_8015C6CC();
    // Sets the number it keeps, and shows the render part if it's on and the number is at least 0.6
    void fn_8015C6E4(bool on, float level);
    // Whether the 0x4E object it points at is playing
    bool fn_8015C73C();
    // The 0x4E object's part, from the handle the object keeps (0 if none)
    Struct_8016B468* fn_8015C8B8() const;
    // Its animation's length (scaled to f), and at this part's speed, and its numbers
    float fn_8015C7C8(float f);
    float fn_8015C840();
    float fn_8015C884();
    // Starts the 0x4E object's part playing
    void fn_8015C944(bool b);
    // The handle of the object it started
    // (an inline accessor; it has no address of its own)
    Struct_80026CAC fn_started() const {
        // NON-MATCHING: first draft
        return unk28;
    }

    // The 0x4E object it started (a handle)
    /* 0x28 */ Struct_80026CAC unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ int unk40;
};

// Makes the part for o from data
Struct_8015C524* fn_8015C58C(Struct_80021F3C* o, Struct_8015CA78_Data* data);
// The part of the 0x4E object o (0 if it has none)
Struct_8016B468* fn_8015CA24(Struct_80021F3C* o);
// Gives the machine type's functions to the scripts (it has none)
void fn_8015CA54(gmMachine* a_machine);

#endif
