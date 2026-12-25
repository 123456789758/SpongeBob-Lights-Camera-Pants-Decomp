#ifndef GAME_UNK_8022FDDC_H
#define GAME_UNK_8022FDDC_H

#include "engine/objects/unk_80027A14.h"
#include "engine/text/unk_800A14C0.h"

// Breakin' Out: The mode part of the watch light, and the helpers it shares with the other parts
// (unk_8022FDDC.cpp). Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_80225C48;
struct Struct_8001C9D4;
struct Struct_80009DAC;

// A wall of the yard: its ends, its plane, and how far the light is from it (worked out each frame)
struct Struct_8023009C_Wall {
    Struct_8023009C_Wall(const Struct_80007C74& p0, const Struct_80007C74& p1);

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_8000DCDC unk18;
    /* 0x28 */ float unk28;
};

// A player the light has just had, and how long they've been out of it
struct Struct_8023009C_Timer {
    // NON-MATCHING: first draft
    Struct_8023009C_Timer(const Struct_80026CAC& h, float t) : unk0(h), unk4(t) {}

    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
};

// The light's settings
struct Struct_80230120_Params {
    /* 0x00 */ Struct_80007C74 unk0;   // the colour with no charge
    /* 0x0C */ Struct_80007C74 unkC;   // the colour with a full one
    /* 0x18 */ Struct_80007C74 unk18;  // the colour once it has caught something
    /* 0x24 */ float unk24;            // the time it takes to catch something
    /* 0x28 */ float unk28;            // the least and the most speed it gains while following
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;            // the time it takes to gain it
    /* 0x34 */ float unk34;            // its acceleration, and deceleration
    /* 0x38 */ float unk38;            // its top speed while wandering
    /* 0x3C */ float unk3C;            // its top speed while following
    /* 0x40 */ float unk40;            // its radius with a full charge, and with none
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;            // how fast the radius changes
    /* 0x4C */ const char* unk4C;      // the name of the shadow's prototype
    /* 0x50 */ const char* unk50;
    /* 0x54 */ const char* unk54;      // the name of the object the beam comes from
    /* 0x58 */ const char* unk58;      // the name of the claw's prototype
    /* 0x5C */ const char* unk5C;      // the name of the arena
};

// What the light's mode part is made from
struct Struct_80230120_Data : public Struct_80027AC4 {
    /* 0x78 */ Struct_80230120_Params unk78;
};

// The searchlight: it wanders about the arena until it finds a player, then follows it until the
// player gets away or has been in it long enough to be caught
class Struct_8023009C : public Struct_8002CE84 {
public:
    Struct_8023009C();
    virtual ~Struct_8023009C();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // The object
    // NON-MATCHING: first draft
    Struct_80021F3C* fn_owner() { return Struct_80023F8C::unk4; }

    void fn_80230120(Struct_80230120_Data* data);
    // The radius of the light on the ground
    float fn_802301EC();
    // Finds what it's over and keeps the ones it has just lost
    void fn_80230B44(float dt);
    // Follows its player
    void fn_80230FDC(float dt);
    // Wanders
    void fn_80231424(float dt);
    // Sets the beam's width
    void fn_80231760(float dt);
    // Moves it, bouncing off the walls
    void fn_80231958(float dt);
    // Works out its colour
    void fn_80231BD8(float dt);
    // Gives the beam, the light and the shadows a colour
    void fn_80231DB0(bool on, const RwRGBA* color);
    // Places the shadows on the two nearest walls
    void fn_80231F18(const Struct_80007C74* pos, const Struct_80007C74* scale);
    bool fn_802322A4(Struct_80021F3C* o, const Struct_8000DCDC* plane,
                     const Struct_80007C74* pos);
    // The square of the distance from p to a wall (0 behind it)
    float fn_80232B9C(const Struct_8023009C_Wall* w, const Struct_80007C74* p);
    // Slows down (true once it has stopped)
    bool fn_80232C34(float a, float dt);
    // The speed it has gained while following
    float fn_80232C58();
    // Changes the player it's after
    void fn_80232C9C(Struct_80021F3C* o);
    // Lets the claw know about the player
    void fn_80232E10(Struct_80021F3C* o);
    // Makes the claw
    bool fn_80232EC0(const Struct_80026CAC& h);
    Struct_80225C48* fn_80232FDC();
    // Sets it up, with the beam's name
    void fn_80233538(const Struct_8009A2A8& name);
    // Makes the walls from the arena's size
    void fn_80233850();
    // Turns back if it has left the arena
    void fn_80233BE8(float dt);
    // Sets a new direction towards the middle of the arena
    void fn_80233D60();
    // Where the beam comes from, and where the light is
    const Struct_80007C74* fn_80234188();
    Struct_80007C74 fn_802341C8();

    /* 0x28 */ Struct_80009A94<Struct_8023009C_Wall> unk28;
    /* 0x38 */ Struct_80026CAC unk38[2];  // the shadows on the walls
    /* 0x40 */ Struct_80026CAC unk40;     // the light on the ground
    /* 0x44 */ Struct_80007C74 unk44;     // the velocity
    /* 0x50 */ Struct_80007C74 unk50;     // the direction it wanders in
    /* 0x5C */ Struct_80007C74 unk5C;     // the light's scale to start with
    /* 0x68 */ Struct_80007C74 unk68;     // the way the beam points
    /* 0x74 */ float unk74;               // the beam's half angle
    /* 0x78 */ float unk78;               // the point light's radius
    /* 0x7C */ float unk7C;               // the radius it's going to
    /* 0x80 */ float unk80;               // the radius
    /* 0x84 */ float unk84;               // how long the player has been out of it
    /* 0x88 */ float unk88;               // how long before it wanders again
    /* 0x8C */ float unk8C;               // the charge
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;               // the charge the colour shows
    /* 0x9C */ Struct_80026CAC unk9C;     // the player it's after
    /* 0xA0 */ Struct_80026CAC unkA0;     // the claw
    /* 0xA4 */ bool unkA4;                // set up
    /* 0xA5 */ bool unkA5;                // stopped by a script
    /* 0xA6 */ bool unkA6;                // turning
    /* 0xA8 */ Struct_80009A94<Struct_8023009C_Timer> unkA8;
    /* 0xB8 */ Struct_80026CAC unkB8;     // the arena
    /* 0xBC */ Struct_80230120_Params unkBC;
    /* 0x11C */ Struct_80026CAC unk11C;   // the beam
    /* 0x120 */ Struct_80026CAC unk120;   // where it comes from
    /* 0x124 */ Struct_80026CAC unk124;   // the point light
};

// Makes one for o from its data
Struct_8023009C* fn_8023009C(Struct_80021F3C* o, Struct_80230120_Data* data);
// Half the size of a collision object along x
float fn_802301E4(Struct_80009DAC* c);
// Springs vel so that pos moves to goal
void fn_80230260(Struct_80007C74* vel, const Struct_80007C74* pos, const Struct_80007C74* goal,
                 float a, float b, float c, float dt);
void fn_80234824(gmMachine* a_machine);

#endif
