#ifndef GAME_UNK_8011154C_H
#define GAME_UNK_8011154C_H

#include "engine/objects/unk_80021BB0.h"

// Tethered & Weathered: The tumbleweed manager (unk_8011154C.cpp): the mode part of the objects of
// type 0x3C. It keeps the wind (which changes now and then, and gusts), and lets the clams,
// tumbleweeds, debris and jellyfish blow past the players, taking them off the world once they've
// gone by. Placeholder names throughout.

class gmMachine;
class gmThread;

// How the manager behaves, as the object's data gives it (the times, speeds and chances it picks
// from; the data's copy is a whole block). Named by where it sits in the block.
struct Struct_8011154C_Settings {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ float unk24;
    /* 0x28 */ float unk28;
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    /* 0x44 */ float unk44;
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;
    /* 0x50 */ float unk50;
    /* 0x54 */ float unk54;
    /* 0x58 */ float unk58;
    /* 0x5C */ float unk5C;
    /* 0x60 */ float unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    /* 0x7C */ float unk7C;
    /* 0x80 */ float unk80;
    /* 0x84 */ float unk84;
    /* 0x88 */ float unk88;
    /* 0x8C */ float unk8C;
    /* 0x90 */ float unk90;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
    /* 0x9C */ float unk9C;
    /* 0xA0 */ float unkA0;
    /* 0xA4 */ float unkA4;
    /* 0xA8 */ float unkA8;
    /* 0xAC */ float unkAC;
    /* 0xB0 */ float unkB0;
    /* 0xB4 */ float unkB4;
    /* 0xB8 */ float unkB8;
    /* 0xBC */ float unkBC;
    /* 0xC0 */ float unkC0;
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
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

// What the objects of type 0x3C are made from: only the part copied is known
struct Struct_80111660_Data : public Struct_80022270 {
    /* 0x60 */ int unk60[6];
    /* 0x78 */ Struct_8011154C_Settings unk78;
};

// A clam (the array at 0x170): its object, how it flies, what it's doing (0-5) and the walker and
// the rope point it's with
struct Struct_8011154C_Entry170 {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ Struct_80026CAC unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ float unk1C;
};

// A tumbleweed (the array at 0x184): its object, how fast it goes across and how high it bounces
struct Struct_8011154C_Entry184 {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
};

// A jellyfish (the array at 0x198): its object, where it's going and how long till it moves again
struct Struct_8011154C_Entry198 {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ Struct_80007C74 unk8;
    /* 0x14 */ float unk14;
    /* 0x18 */ Struct_80007C74 unk18;
};

// An object with a time left to live (the array at 0x1A8)
struct Struct_8011154C_Entry1A8 {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
};

// A piece of debris (the array at 0x1B8): its object and how fast it goes
struct Struct_8011154C_Entry1B8 {
    /* 0x00 */ Struct_80026CAC unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};

// The manager part
class Struct_8011154C : public Struct_8002CE84, public Struct_8011154C_Settings {
public:
    Struct_8011154C() : Struct_8002CE84(0, 4, 0) {
        unk158 = 5.0f;
        unk154 = -1.0f;
        unk160 = -1.0f;
        unk180 = 0.0f;
        unk194 = 0.0f;
        unk1C8 = 0.0f;
        unk164 = 0.0f;
        unk168 = 0.0f;
        unk15C = false;
        unk16C = 0.0f;
        unk128 = false;
        unk12A = false;
        unk129 = false;
        unk12B = false;
        unk12C = false;
    }
    virtual ~Struct_8011154C();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    virtual void fn_vt18();

    // The wind (negative to the left): what always blows, and what the gust adds to it
    float fn_wind() const {
        return unk154 < 0.0f ? unk154 - unk16C * unk164 : unk154 + unk16C * unk164;
    }
    // Moves the wind on, and the gusts
    void fn_80111BBC(float dt);
    // Moves the clams, spawning them
    void fn_801122D0(float dt);
    // Moves the tumbleweeds, spawning them
    void fn_80113984(float dt);
    // Moves the jellyfish
    void fn_80114458(float dt);
    // Takes the objects with a time left off the world when it's up
    void fn_80114A8C(float dt);
    // Moves the debris, spawning it
    void fn_80114C70(float dt);
    // Whether a player is near enough to the tumbleweed at pos to catch it (and tells it)
    bool fn_801154E0(const Struct_80007C74* pos, Struct_80021F3C* o);
    // Whether a player has caught the clam e (and starts it being carried)
    bool fn_801155C0(Struct_8011154C_Entry170* e);
    // Sends the clam e into the state it's in once it's landed
    void fn_80115BF0(Struct_8011154C_Entry170* e, Struct_80021F3C* clam);
    // What happens to the clams the walker o has hold of: lands them (or throws them off)
    void fn_80115E84(Struct_80021F3C* o, bool landed, float dt);
    // Whether the tumbleweed at x is within reach of a point a way off it
    bool fn_80116350(const float* pos, float radius);
    // Finds the clam flying nearest to the point's x, and moves the point to it
    bool fn_80116450(float* pos);
    // Makes a jellyfish at pos
    void fn_80116518(Struct_80007C74* pos, float speed);

    /* 0x128 */ bool unk128;
    /* 0x129 */ bool unk129;
    /* 0x12A */ bool unk12A;
    /* 0x12B */ bool unk12B;
    /* 0x12C */ bool unk12C;
    // How many players there are, where they are and their objects
    /* 0x130 */ int unk130;
    /* 0x134 */ Struct_80009A94<Struct_80007C74> unk134;
    /* 0x144 */ Struct_80009A94<Struct_80021F3C*> unk144;
    // The wind now, and the wind it's going to
    /* 0x154 */ float unk154;
    /* 0x158 */ float unk158;
    /* 0x15C */ bool unk15C;
    /* 0x160 */ float unk160;
    // The gust: how strong it is, how long till it changes, and how much of it is felt
    /* 0x164 */ float unk164;
    /* 0x168 */ float unk168;
    /* 0x16C */ float unk16C;
    /* 0x170 */ Struct_80009A94<Struct_8011154C_Entry170> unk170;
    /* 0x180 */ float unk180;
    /* 0x184 */ Struct_80009A94<Struct_8011154C_Entry184> unk184;
    /* 0x194 */ float unk194;
    /* 0x198 */ Struct_80009A94<Struct_8011154C_Entry198> unk198;
    /* 0x1A8 */ Struct_80009A94<Struct_8011154C_Entry1A8> unk1A8;
    /* 0x1B8 */ Struct_80009A94<Struct_8011154C_Entry1B8> unk1B8;
    /* 0x1C8 */ float unk1C8;
};

// Makes the manager part for o from its data
Struct_8011154C* fn_80111660(Struct_80021F3C* o, Struct_80111660_Data* data);
// The floor's height under pos (-20 if there isn't one)
float fn_80111B90(Struct_80021F3C* o, const float* pos);

// The scripts' functions for the manager
int fn_80116720(gmThread* a_thread);
int fn_80116854(gmThread* a_thread);
int fn_80116924(gmThread* a_thread);
int fn_801169F4(gmThread* a_thread);
int fn_80116AC4(gmThread* a_thread);
int fn_80116B94(gmThread* a_thread);
int fn_80116C64(gmThread* a_thread);
// TW_DestroyAllClams(): takes all the clams off the world
int fn_80116D50(gmThread* a_thread);

// Makes the scripts' functions for the tumbleweed manager known to the machine
void fn_80116EF8(gmMachine* a_machine);

#endif
