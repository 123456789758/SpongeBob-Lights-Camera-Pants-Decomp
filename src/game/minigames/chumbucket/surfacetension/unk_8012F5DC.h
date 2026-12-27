#ifndef GAME_UNK_8012F5DC_H
#define GAME_UNK_8012F5DC_H

#include "game/players/unk_800BE874.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80032EE0.h"

// Surface Tension: The behaviour of the players (unk_8012F5DC.cpp): each player is a character that
// walks about steered by a pad (or by itself), can wind up and dash, swipe at bubbles, falls down
// holes, is knocked about, trapped in a bubble and zapped, and counts the score it earns. A state
// machine of 12 states runs it, and the scripts of its object are told about each thing it does.
// Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_80023FF8;
class Struct_80127890;

// What the part's made from (the object type's data): what the base reads comes first
struct Struct_8012F660_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ float unkDC;
    // The name of its rumble curve
    /* 0xE0 */ const char* unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    // The name of the object that has the hole manager's part
    /* 0xF0 */ const char* unkF0;
    /* 0xF4 */ float unkF4;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ float unkFC;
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
};

class Struct_8012F5DC : public Struct_800BE874 {
public:
    Struct_8012F5DC();
    virtual ~Struct_8012F5DC();
    // Steps it on by dt: runs the state it's in
    virtual void fn_vt2C(float dt);
    // Switches it on: finds the hole manager and tunes what the data gave
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // 0x80138BA8
    // Its animations (and how many), and names them
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 17;
        return unk4C4;
    }
    virtual void fn_vt58();
    // Starts a footstep sound when a walking animation says so
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    // Goes to a state (the one the character leaves is told to the scripts)
    void fn_8012FA80(int state);
    // The states: standing about (steered by the pad or by itself), walking, winding up, dashing,
    // falling down a hole, being dragged out of it, being knocked, swiping, trapped in a bubble,
    // zapped, dazed and stunned
    void fn_801303DC(float dt);
    void fn_80131304(float dt);
    void fn_80131374(float dt);
    void fn_80132400(float dt);
    void fn_8013277C(float dt);
    void fn_80133378(float dt);
    void fn_80133894(float dt);
    void fn_80133CE0(float dt);
    void fn_80134140(float dt);
    void fn_80134C78(float dt);
    void fn_80134D84(float dt);
    void fn_80135138(float dt);
    // Walks about by itself (no pad)
    void fn_80130C20(float dt);
    // Steers it from what the probes see
    void fn_80137A38(Struct_800331EC* mover, float dt);
    // Gets knocked by a dirty bubble
    void fn_801351C4(Struct_80007C74& from, float push);
    // Runs into the other players when it's dashing
    void fn_801355E8();
    // Falls into the hole group's nearest hole when it's near one
    void fn_80135AC8();
    // Gets knocked in a direction (and whether by a dash)
    void fn_80135E0C(Struct_80007C74& dir, bool dash);
    // Whether it can be knocked or hurt now
    bool fn_80135E44();
    // Adds to its score (never below 0), and tells the scripts
    void fn_80135E84(int n);
    // Plays the animations for how it's moving (blends walking and running by speed)
    void fn_801360FC(Struct_800331EC* mover, Struct_8001DA18* anim);
    // Starts winding up for a dash
    void fn_80136E00();
    // Pops the bubbles it's hit in front of itself
    void fn_80137088();
    // Gets knocked about when it's been hit
    void fn_8013736C();
    // Starts being trapped in a bubble and being zapped (the time they last), and getting dazed
    void fn_80137660(float t);
    void fn_8013773C(float t, float stun);
    void fn_80137814();
    // Whether it can be dazed
    bool fn_80137854();
    // Freezes it for a time, and speeds it up for a time
    void fn_80137890(float t);
    void fn_8013797C(float speed, float t);
    // How much a rumble curve gives it now (negated for one that isn't steered by a pad)
    float fn_801379E8(int curve);
    // The weight of the curve at t (1 if it hasn't one)
    float fn_80138B58(float t);

    // How far into the animation of slot i it is (0 to 1)
    float fn_phase(int i) { return unk4C4[i].fn_phase(); }
    // The mover of its object
    Struct_800331EC* fn_mover() const {
        return static_cast<Struct_800331EC*>(fn_object()->unk28);
    }
    // The camera of its pad's view
    Struct_80023FF8* fn_camera() const;

    /* 0x39C */ int unk39C;
    /* 0x3A0 */ int unk3A0;
    /* 0x3A4 */ Struct_80026CAC unk3A4;
    /* 0x3A8 */ float unk3A8;
    /* 0x3AC */ float unk3AC;
    /* 0x3B0 */ float unk3B0;
    /* 0x3B4 */ bool unk3B4;
    /* 0x3B8 */ float unk3B8;
    /* 0x3BC */ float unk3BC;
    /* 0x3C0 */ float unk3C0;
    /* 0x3C4 */ float unk3C4;
    /* 0x3C8 */ float unk3C8;
    /* 0x3CC */ float unk3CC;
    /* 0x3D0 */ float unk3D0;
    /* 0x3D4 */ float unk3D4;
    /* 0x3D8 */ int unk3D8;
    /* 0x3DC */ float unk3DC;
    /* 0x3E0 */ float unk3E0;
    /* 0x3E4 */ float unk3E4;
    /* 0x3E8 */ float unk3E8;
    /* 0x3EC */ float unk3EC;
    /* 0x3F0 */ Struct_8002A578* unk3F0;
    /* 0x3F4 */ int unk3F4;
    /* 0x3F8 */ float unk3F8;
    /* 0x3FC */ float unk3FC;
    /* 0x400 */ float unk400;
    /* 0x404 */ bool unk404;
    /* 0x408 */ int unk408;
    /* 0x40C */ Struct_80007C74 unk40C;
    /* 0x418 */ Struct_80007C74 unk418;
    /* 0x424 */ float unk424;
    /* 0x428 */ Struct_80026CAC unk428;
    /* 0x42C */ float unk42C;
    /* 0x430 */ int unk430;
    /* 0x434 */ Struct_80007C74 unk434;
    /* 0x440 */ bool unk440;
    /* 0x444 */ int unk444;
    /* 0x448 */ int unk448;
    /* 0x44C */ float unk44C;
    /* 0x450 */ float unk450;
    /* 0x454 */ float unk454;
    /* 0x458 */ float unk458;
    /* 0x45C */ int unk45C;
    /* 0x460 */ int unk460;
    /* 0x464 */ float unk464;
    /* 0x468 */ float unk468;
    /* 0x46C */ bool unk46C;
    /* 0x46D */ bool unk46D;
    /* 0x470 */ float unk470;
    /* 0x474 */ float unk474;
    /* 0x478 */ float unk478;
    /* 0x47C */ float unk47C;
    /* 0x480 */ float unk480;
    /* 0x484 */ float unk484;
    /* 0x488 */ float unk488;
    /* 0x48C */ float unk48C;
    /* 0x490 */ float unk490;
    /* 0x494 */ float unk494;
    /* 0x498 */ float unk498;
    /* 0x49C */ float unk49C;
    /* 0x4A0 */ float unk4A0;
    /* 0x4A4 */ float unk4A4;
    /* 0x4A8 */ float unk4A8;
    /* 0x4AC */ float unk4AC;
    /* 0x4B0 */ float unk4B0;
    /* 0x4B4 */ bool unk4B4;
    /* 0x4B8 */ int unk4B8;
    /* 0x4BC */ const char* unk4BC;
    /* 0x4C0 */ Struct_80026CAC unk4C0;
    /* 0x4C4 */ Struct_8001C9D4 unk4C4[17];
    /* 0x7F4 */ int unk7F4;
};

// Makes a player's part for o from its data
Struct_8012F5DC* fn_8012F660(Struct_80021F3C* o, Struct_8012F660_Data* data);

// The scripts' functions: the player's score, adding to it, freezing and speeding it up, and so on
int fn_801366EC(gmThread* a_thread);
int fn_801367CC(gmThread* a_thread);
int fn_8013689C(gmThread* a_thread);
int fn_8013698C(gmThread* a_thread);
int fn_80136B04(gmThread* a_thread);
int fn_80136C14(gmThread* a_thread);
int fn_80136D28(gmThread* a_thread);

// Registers the scripts' functions for the players
void fn_80136DD0(gmMachine* a_machine);

#endif
