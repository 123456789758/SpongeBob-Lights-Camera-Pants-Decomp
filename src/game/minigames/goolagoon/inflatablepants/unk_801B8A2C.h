#ifndef GAME_UNK_801B8A2C_H
#define GAME_UNK_801B8A2C_H

#include "game/players/unk_800B608C.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/goolagoon/inflatablepants/unk_801D7720.h"

class Struct_801C0A78;
struct Struct_8001C9D4;

// Inflatable Pants: The character (type 0x61, unk_801B8A2C.cpp): it has two sets of bones it slides
// apart, an object hung on it and an effect. Placeholder names throughout.

// What the character is made from, after the mode's data
struct Struct_801B8A2C_Settings {
    /* 0x00 */ float unk0;  // how far the bones slide, per axis
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;  // how long the effect runs on for
    /* 0x10 */ float unk10;  // the slowest and fastest speed
    /* 0x14 */ float unk14;
    /* 0x18 */ const char* unk18;  // what's hung on it
    /* 0x1C */ const char* unk1C;  // the bones each side starts at
    /* 0x20 */ const char* unk20;
};

struct Struct_801B8A2C_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ Struct_801B8A2C_Settings unkC4;
};

// The character's object
class Struct_801B8A2C : public Struct_800B73C8 {
public:
    Struct_801B8A2C(const Struct_80026CAC& h);
    virtual ~Struct_801B8A2C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt28();
    virtual bool fn_vt30();
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // Finds its bones, and makes and hangs its object
    virtual void fn_vt10();
    // 0x801B9974
    virtual unsigned int fn_vt44() {
        return 0x61;
    }

    // Tells the script once its animation has finished its blend
    void fn_801B8CE0();
    // Its radius
    float fn_801B8D74() const;
    // Its middle
    Struct_80007C74 fn_801B8DF0() const;
    // Its mode part
    Struct_801C0A78* fn_801B9054() const;
    // Sets how far it's open, to be applied again
    void fn_801B905C(float f);
    // Slides the bones apart
    void fn_801B906C();
    // Steps the effect's timer on
    void fn_801B9240(float dt);
    // How far it moved last step
    Struct_80007C74 fn_801B9264() const;
    // Stops the effect
    void fn_801B9280();
    // Runs the effect while it's wanted and for a while after
    void fn_801B92B4(float dt);
    // Turns the object hung on it to face along dir, with the given up, and switches it on
    void fn_801B93A8(const Struct_80007C74* dir, Struct_80007C74* up);

    /* 0x80 */ float unk80;  // how far it's open (0 to 1)
    /* 0x84 */ bool unk84;  // whether the bones have been slid
    /* 0x85 */ bool unk85;
    /* 0x88 */ float unk88;
    /* 0x8C */ bool unk8C;  // whether the effect is wanted
    /* 0x90 */ float unk90;  // the effect's time left
    /* 0x94 */ Struct_80026CAC unk94;  // the object hung on it
    /* 0x98 */ int unk98;  // the two sides' first and last bones
    /* 0x9C */ int unk9C;
    /* 0xA0 */ int unkA0;
    /* 0xA4 */ int unkA4;
    /* 0xA8 */ Struct_80007C74 unkA8;  // its mover's gravity
    /* 0xB4 */ Struct_80007C74 unkB4;  // where it was placed
    /* 0xC0 */ Struct_80007C74 unkC0;  // how far it moved
    /* 0xCC */ Struct_80007C74 unkCC;  // where it was
    /* 0xD8 */ bool unkD8;  // whether unkCC is set
    /* 0xDC */ Struct_80007C74 unkDC;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ bool unkEC;  // whether the script has been told
    /* 0xF0 */ Struct_801B8A2C_Settings unkF0;
    /* 0x114 */ Struct_801D7720 unk114;
};

#endif
