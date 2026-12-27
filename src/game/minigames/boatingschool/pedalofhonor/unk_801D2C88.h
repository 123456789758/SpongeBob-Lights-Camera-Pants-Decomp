#ifndef GAME_UNK_801D2C88_H
#define GAME_UNK_801D2C88_H

#include "engine/physics/unk_80009DAC.h"
#include "game/players/unk_800BE874.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D1E48.h"

// Pedal of Honor: The player's part (unk_801D2C88.cpp). Placeholder names throughout.

class Struct_800331EC;
class Struct_8001DA18;

// What the part is made from
struct Struct_801D2C88_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the ramps object's name
    /* 0xC8 */ int unkC8;          // the lane
    /* 0xCC */ const char* unkCC;  // the name of the object that's attached to it
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ int unkF4;
    /* 0xF8 */ Struct_80007C74 unkF8;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
};

// The player's part: it pedals along a lane, jumps off ramps, does tricks and keeps score
class Struct_801D2C88 : public Struct_800BE874 {
public:
    Struct_801D2C88();
    virtual ~Struct_801D2C88();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // 0x801D76F8
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 17;
        return unk490;
    }
    // Sets up its animations
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    // Changes what it's doing (0 riding, 1 being scripted, 2 crashing)
    void fn_801D31D8(int state);
    // A frame of riding, of being scripted and of crashing
    void fn_801D34F8(float dt);
    void fn_801D4260(float dt);
    void fn_801D42A8(float dt);
    // Steers along the lane (setting jump when it may pedal)
    void fn_801D3E70(float dt, bool* pedal);
    // The next trick to do by itself (-1 for none)
    int fn_801D3F94();
    // Adds to the score and tells the scripts
    void fn_801D4364(int points);
    // The part of the ramps object (0 if it's gone)
    Struct_801D1ECC* fn_801D43C4();
    // Picks the animations
    void fn_801D4410(Struct_800331EC* mover, Struct_8001DA18* anim);
    // What happens when it runs into o
    void fn_801D533C(Struct_80021F3C* o, Struct_8000A870* hit);
    // Which way (-1, 0, 1) to steer to keep clear on the way to target
    int fn_801D5944(Struct_800059D4* target);
    // Takes off from the ramp ahead
    void fn_801D67B0(float x);

    /* 0x39C */ int unk39C;  // what it's doing
    /* 0x3A0 */ bool unk3A0;  // whether the scripts are in charge
    /* 0x3A1 */ char unk3A1[3];
    /* 0x3A4 */ bool unk3A4;  // whether to pick new tricks
    /* 0x3A8 */ int unk3A8[10];  // the tricks it'll do by itself
    /* 0x3D0 */ int unk3D0;
    /* 0x3D4 */ int unk3D4;  // the score
    // Its velocity: along the lane, up, and across
    /* 0x3D8 */ Struct_80007C74 unk3D8;
    /* 0x3E4 */ float unk3E4;  // the boost
    /* 0x3E8 */ bool unk3E8;
    /* 0x3E9 */ bool unk3E9;  // whether it's boosting
    /* 0x3EC */ float unk3EC;  // how long it's boosted
    /* 0x3F0 */ float unk3F0;  // how long the boost takes
    /* 0x3F4 */ float unk3F4;  // the boost it started with
    /* 0x3F8 */ float unk3F8;  // and goes to
    /* 0x3FC */ float unk3FC;
    /* 0x400 */ bool unk400;  // whether the pedal was pressed
    /* 0x404 */ float unk404;  // the jump's upward speed
    /* 0x408 */ float unk408;  // and where it takes off
    /* 0x40C */ int unk40C;    // the jump's stage
    /* 0x410 */ int unk410;    // the ramp's type
    /* 0x414 */ float unk414;  // how long the jump takes
    /* 0x418 */ float unk418;  // and has taken
    /* 0x41C */ bool unk41C;
    /* 0x420 */ float unk420;  // the time allowed between jumps to score for them
    /* 0x424 */ int unk424;    // and the points
    /* 0x428 */ float unk428;  // the time since landing
    /* 0x42C */ bool unk42C;  // whether it's on slow ground
    /* 0x42D */ bool unk42D;  // whether it touched slow ground this frame
    /* 0x430 */ Struct_8009A2A8 unk430;  // the slow ground's name
    /* 0x434 */ float unk434;  // the speed across
    /* 0x438 */ float unk438;  // the top speed
    /* 0x43C */ float unk43C;  // the acceleration
    /* 0x440 */ float unk440;  // the friction
    /* 0x444 */ float unk444;  // and on slow ground
    /* 0x448 */ float unk448;  // how much slow ground slows it
    /* 0x44C */ float unk44C;
    /* 0x450 */ float unk450;
    /* 0x454 */ Struct_80007C74 unk454;  // how it bounces off things
    /* 0x460 */ float unk460;  // the tricks' speeds
    /* 0x464 */ float unk464;
    /* 0x468 */ float unk468;
    /* 0x46C */ const char* unk46C;
    /* 0x470 */ Struct_80026CAC unk470;  // the ramps object
    /* 0x474 */ int unk474;              // the lane
    /* 0x478 */ const char* unk478;
    /* 0x47C */ Struct_80026CAC unk47C;  // the attached object
    // The collision callback it took over
    /* 0x480 */ void (*unk480)(Struct_80009DAC* self, Struct_80009DAC* other, int touch,
                               Struct_8000A870* hit);
    /* 0x484 */ bool unk484;
    /* 0x485 */ bool unk485;  // whether it just landed
    /* 0x488 */ int unk488;   // the trick it's doing (-1 none)
    /* 0x48C */ float unk48C;  // how far through a trick before the next can start
    /* 0x490 */ Struct_8001C9D4 unk490[17];
    /* 0x7C0 */ float unk7C0;  // where the ramp it took off from was
    /* 0x7C4 */ float unk7C4;
};

// Makes the part for o
Struct_8002CE84* fn_801D2E4C(Struct_80021F3C* o, Struct_80022270* data);
// Registers its scripts' functions
void fn_801D530C(gmMachine* a_machine);

#endif
