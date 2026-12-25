#ifndef GAME_UNK_80201614_H
#define GAME_UNK_80201614_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/memory/unk_8009597C.h"
#include "game/players/unk_800BE874.h"

class gmMachine;
class gmThread;
class Struct_80201508;

// Floor It: The car race's behaviour part (unk_80201614.cpp): it drives the car, with its script
// functions. The names are made up.

// One of the spheres the car collides with: where it is on the car, and where it is now and after
// this step
struct Struct_80207B8C {
    Struct_80207B8C();

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80007C74 unk18;
    /* 0x24 */ float unk24;  // its radius
    /* 0x28 */ bool unk28;  // whether it's moving forwards
};

// A transform: the same rows as RwMatrix, but its flags start clear and it's copied as one block
#pragma cpp_extensions on
struct Struct_80201614_Matrix {
    Struct_80201614_Matrix() { unkC = 0; }

    union {
        struct {
            /* 0x00 */ RwV3d unk0;
            /* 0x0C */ unsigned int unkC;
            /* 0x10 */ RwV3d unk10;
            /* 0x1C */ unsigned int unk1C;
            /* 0x20 */ RwV3d unk20;
            /* 0x2C */ unsigned int unk2C;
            /* 0x30 */ RwV3d unk30;
            /* 0x3C */ unsigned int unk3C;
        };
        /* 0x00 */ RwMatrix rw;  // for RenderWare
    };
};
#pragma cpp_extensions reset

// How a car is moving
struct Struct_80201614_Motion {
    Struct_80201614_Motion()
        : unk0(0.0f, 0.0f, 0.0f), unkC(0.0f), unk10(0.0f), unk14(0.0f), unk18(0.0f), unk1C(0.0f),
          unk20(0.0f), unk24(-1), unk28(0.0f, 0.0f, 0.0f), unk34(-1), unk38(-1), unk3C(-1.0f),
          unk40(0), unk44(0.0f), unk48(3.1415927f), unk58(0.0f), unk5C(0.0f), unk60(0.0f),
          unk65(true) {}

    /* 0x00 */ Struct_80007C74 unk0;  // the velocity
    /* 0x0C */ float unkC;  // how fast it spins
    /* 0x10 */ float unk10;  // how fast it turns
    /* 0x14 */ float unk14;  // the steering it's heading for
    /* 0x18 */ float unk18;  // the steering
    /* 0x1C */ float unk1C;  // its speed forwards
    /* 0x20 */ float unk20;  // its speed sideways
    /* 0x24 */ int unk24;  // the sphere that hit a wall (-1 if none)
    /* 0x28 */ Struct_80007C74 unk28;  // the wall's normal
    /* 0x34 */ int unk34;  // the sphere that hit a car (-1 if none)
    /* 0x38 */ int unk38;  // which car it hit
    /* 0x3C */ float unk3C;  // how long it's still boosting
    /* 0x40 */ int unk40;
    /* 0x44 */ float unk44;  // the body's bobbing
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;  // how much goo slows it
    /* 0x50 */ float unk50;  // how much being off the road slows it
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;  // how long it's still power sliding
    /* 0x5C */ float unk5C;  // how fast it's being spun
    /* 0x60 */ float unk60;  // how long it's still being spun
    /* 0x64 */ bool unk64;  // braking
    /* 0x65 */ bool unk65;  // the throttle works
};

// What a car's part keeps about its engine and the ground
struct Struct_80201614_State {
    Struct_80201614_State() {
        unk4 = static_cast<Struct_80021F3C*>(0);
        unk8 = static_cast<Struct_80021F3C*>(0);
        unkC = static_cast<Struct_80021F3C*>(0);
        unk10 = 0;
        unk18 = 0.0f;
        unk20 = 24.0f;
        unk1C = 0.0f;
        unk24 = false;
        unk25 = false;
        unk26 = false;
        unk0 = 1.1f;
    }

    /* 0x00 */ float unk0;  // the computer's skill
    /* 0x04 */ Struct_80026CAC unk4;  // the engine's sound
    /* 0x08 */ Struct_80026CAC unk8;  // the shadow
    /* 0x0C */ Struct_80026CAC unkC;  // what spins on the driver
    /* 0x10 */ int unk10;  // how much goo it's in
    /* 0x14 */ const char* unk14;  // the shadow's name
    /* 0x18 */ float unk18;  // how far round it has spun
    /* 0x1C */ float unk1C;  // how fast it spins
    /* 0x20 */ float unk20;  // the fastest it spins
    /* 0x24 */ bool unk24;  // throttle open
    /* 0x25 */ bool unk25;  // off the road
    /* 0x26 */ bool unk26;  // on a ripple strip
};

// What a car's part is made from (the object type's data)
struct Struct_80201858_Data : public Struct_800BEBE8_Data {
    /* 0x0C4 */ const char* unkC4;  // the race's object
    /* 0x0C8 */ float unkC8;
    /* 0x0CC */ float unkCC;
    /* 0x0D0 */ float unkD0;
    /* 0x0D4 */ float unkD4;
    /* 0x0D8 */ float unkD8;
    /* 0x0DC */ int unkDC;
    /* 0x0E0 */ float unkE0;
    /* 0x0E4 */ float unkE4;
    /* 0x0E8 */ float unkE8;
    /* 0x0EC */ float unkEC;
    /* 0x0F0 */ float unkF0;
    /* 0x0F4 */ float unkF4;
    /* 0x0F8 */ float unkF8;
    /* 0x0FC */ float unkFC;
    /* 0x100 */ float unk100;
    /* 0x104 */ float unk104;
    /* 0x108 */ float unk108;
    /* 0x10C */ float unk10C;
    /* 0x110 */ float unk110;
    /* 0x114 */ float unk114;
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;
    /* 0x124 */ float unk124;
    /* 0x128 */ float unk128;
    /* 0x12C */ float unk12C;
    /* 0x130 */ float unk130;
    /* 0x134 */ float unk134;
    /* 0x138 */ float unk138;
    /* 0x13C */ float unk13C;
    /* 0x140 */ int unk140;
    /* 0x144 */ int unk144;
    /* 0x148 */ float unk148;
    /* 0x14C */ float unk14C;
    /* 0x150 */ float unk150;
    /* 0x154 */ float unk154;
    /* 0x158 */ float unk158;
    /* 0x15C */ float unk15C;
    /* 0x160 */ float unk160;
    /* 0x164 */ float unk164;
    /* 0x168 */ const char* unk168;
    /* 0x16C */ float unk16C;
    /* 0x170 */ float unk170;
};

// A car's behaviour part
class Struct_80201614 : public Struct_800BE874 {
public:
    Struct_80201614();
    virtual ~Struct_80201614();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    virtual void fn_vt18();
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();

    // Picks the animations to play
    void fn_80201DF0();
    // Stops the car and puts it back on the ground where its object is
    void fn_80202624();
    void fn_802027F8();
    // Friction, sliding and spinning
    void fn_8020280C(float dt);
    // Where the spheres are now and after dt
    void fn_80202E3C(float dt);
    // How far into dt it hits a wall (dt if it doesn't)
    float fn_802032B8(float dt);
    // How far into dt it hits another car (t if that's later)
    float fn_80203480(float t, float dt);
    // Sets it spinning from a push at point
    void fn_80203C28(Struct_80007C74* point, const Struct_80007C74* push);
    // Moves it, bouncing off walls and cars
    void fn_80203F68(float dt);
    // Leans and bobs its model
    void fn_80205354(float dt);
    // Puts its shadow on the ground, and finds what it's driving on
    void fn_802056F0();
    // Drives it from the pad (or the race, for the computer's cars)
    void fn_80205A6C(float dt);
    // Coasts (while the scripts have it)
    void fn_802060E8(float dt);
    // Drives a computer's car
    void fn_80206190(float dt);
    // Call a function of its object's script
    void fn_80206A18(const char* name);
    void fn_80206C48(const char* name, float v);
    void fn_80206EC0(const char* name, Struct_80021F3C* other, float v);

    // Steers towards target at unk51C
    void fn_steer(float dt);

    /* 0x39C */ Struct_8001C9D4 unk39C[7];  // the animations
    /* 0x4EC */ const char* unk4EC;  // the race's object's name
    /* 0x4F0 */ Struct_80026CAC unk4F0;  // and its handle
    /* 0x4F4 */ float unk4F4;  // half its length
    /* 0x4F8 */ float unk4F8;  // its width
    /* 0x4FC */ float unk4FC;  // how long its nose is
    /* 0x500 */ float unk500;
    /* 0x504 */ float unk504;
    /* 0x508 */ int unk508;  // whether it's heavy
    /* 0x50C */ float unk50C;  // acceleration
    /* 0x510 */ float unk510;
    /* 0x514 */ float unk514;  // braking
    /* 0x518 */ float unk518;  // the sharpest turn
    /* 0x51C */ float unk51C;  // how fast it steers
    /* 0x520 */ float unk520;
    /* 0x524 */ float unk524;
    /* 0x528 */ float unk528;
    /* 0x52C */ float unk52C;
    /* 0x530 */ float unk530;
    /* 0x534 */ float unk534;
    /* 0x538 */ float unk538;
    /* 0x53C */ float unk53C;
    /* 0x540 */ float unk540;
    /* 0x544 */ float unk544;
    /* 0x548 */ float unk548;
    /* 0x54C */ float unk54C;
    /* 0x550 */ float unk550;
    /* 0x554 */ float unk554;
    /* 0x558 */ float unk558;
    /* 0x55C */ float unk55C;
    /* 0x560 */ float unk560;
    /* 0x564 */ float unk564;
    /* 0x568 */ float unk568;
    /* 0x56C */ int unk56C;
    /* 0x570 */ int unk570;
    /* 0x574 */ float unk574;  // the boost's push
    /* 0x578 */ float unk578;  // how long a boost lasts
    /* 0x57C */ float unk57C;  // the same, as the data gives them
    /* 0x580 */ float unk580;
    /* 0x584 */ float unk584;
    /* 0x588 */ float unk588;  // lean
    /* 0x58C */ float unk58C;  // bobbing speeds
    /* 0x590 */ float unk590;
    /* 0x594 */ float unk594;  // bobbing size
    /* 0x598 */ Struct_80201614_State unk598;
    /* 0x5C0 */ Struct_80201614_Matrix unk5C0;  // where it is
    /* 0x600 */ Struct_80207B8C unk600[12];
    /* 0x810 */ bool unk810;  // the spheres are worked out
    /* 0x814 */ Struct_80201614_Motion unk814;
    /* 0x87C */ Struct_80201614_Motion unk87C;
    /* 0x8E4 */ int unk8E4;  // 1 while the scripts have it
    /* 0x8E8 */ char unk8E8[8];
};

// Makes a car's part for o
Struct_80201614* fn_80201858(Struct_80201508* o, Struct_80201858_Data* data);
// Registers the car's script functions
void fn_80207B5C(gmMachine* m);
// Makes a car's part in p
Struct_80201614* fn_80207BF8(Struct_80201614* p);

#endif
