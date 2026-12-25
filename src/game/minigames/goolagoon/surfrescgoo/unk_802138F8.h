#ifndef GAME_UNK_802138F8_H
#define GAME_UNK_802138F8_H

#include "game/players/unk_800BE874.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/animation/unk_8001C9D4.h"

class gmMachine;
struct Struct_80219850;
class Struct_80218D9C;

// Surf Resc-Goo: The fisher part (unk_802138F8.cpp): it walks to a spot, casts a line, reels items
// in from the whirlpool and keeps score. The names are made up.

class Struct_800331EC;

// What the fisher's part is made from
struct Struct_8021397C_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the whirlpool's name
    /* 0xC8 */ const char* unkC8;  // the bone the rod goes on
    /* 0xCC */ const char* unkCC;  // the rod's name
    /* 0xD0 */ const char* unkD0;  // the line's name
    /* 0xD4 */ const char* unkD4;  // the hook's name
    /* 0xD8 */ float unkD8;        // gravity
    /* 0xDC */ float unkDC;        // how close the hook has to get to an item
    /* 0xE0 */ float unkE0;        // the line's length
    /* 0xE4 */ float unkE4;        // how long to full power
    /* 0xE8 */ float unkE8;        // how wide its lane is
    /* 0xEC */ float unkEC;        // how fast it reels in
    /* 0xF0 */ float unkF0;        // how high the catch swings
};

// The fisher: the object's mode part
class Struct_8021397C : public Struct_800BE874 {
public:
    // Inline; only used by the factory
    Struct_8021397C()
        : unk3B4(), unk3D0(), unk41C(), unk428(), unk438() {
        // NON-MATCHING: first draft
        unk414 = 0;
        unk454 = 0;
        unk440.x = unk440.y = unk440.z = 0.0f;
        unk3A8.x = unk3A8.y = unk3A8.z = 0.0f;
        unk3B4.unk0 = 0;
        unk3D0.unk0 = 0;
        unk3D4.x = unk3D4.y = unk3D4.z = 0.0f;
        unk3E0.x = unk3E0.y = unk3E0.z = 0.0f;
        unk3A4 = false;
    }
    virtual ~Struct_8021397C();
    virtual void fn_vt0C();
    virtual bool fn_vt14();
    virtual void fn_vt2C(float dt);
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    // Changes what it's doing
    void fn_80213D64(int state);
    // What it does in each state
    void fn_80214060(float dt);
    void fn_802140C4(float dt);
    void fn_80214840(float dt);
    void fn_80214C28(float dt);
    void fn_80215954(float dt);
    void fn_80215EA0(float dt);
    // Starts reeling in
    void fn_80215B48();
    // Adds to its score
    void fn_802161CC(int points, bool good);
    // Swings the hook on the line
    void fn_80216240(float dt);
    // Whether it's only walking, or has just missed
    // NON-MATCHING: first draft
    bool fn_free() const { return unk39C == 0 || unk39C == 5; }
    // Whether the lane is free to cast
    bool fn_8021675C();
    // Steers the computer's walk round walls
    void fn_80216888(float dt, Struct_800331EC* mover);
    // The whirlpool (0 if there's none)
    Struct_80218D9C* fn_80217344();
    // Plays the walking animations
    void fn_80217390(Struct_800331EC* mover, Struct_8001DA18* anim);

    /* 0x39C */ int unk39C;  // what it's doing
    /* 0x3A0 */ int unk3A0;  // the step of it
    /* 0x3A4 */ bool unk3A4;  // a script's waiting for the reel to finish
    /* 0x3A8 */ Struct_80007C74 unk3A8;  // where it's walking to
    /* 0x3B4 */ Struct_80026CAC unk3B4;  // the item it's after
    /* 0x3B8 */ float unk3B8;  // how long it's been after it
    /* 0x3BC */ bool unk3BC;
    /* 0x3C0 */ float unk3C0;  // a timer
    /* 0x3C4 */ float unk3C4;  // how long to full power
    /* 0x3C8 */ float unk3C8;  // how long the cast takes
    /* 0x3CC */ float unk3CC;  // the cast's power
    /* 0x3D0 */ Struct_80026CAC unk3D0;  // the item the hook's going for
    /* 0x3D4 */ Struct_80007C74 unk3D4;  // where the hook's going
    /* 0x3E0 */ Struct_80007C74 unk3E0;  // where it flies from
    /* 0x3EC */ Struct_80007C74 unk3EC;  // where reeling starts
    /* 0x3F8 */ Struct_80007C74 unk3F8;  // and ends
    /* 0x404 */ float unk404;  // the time reeled
    /* 0x408 */ float unk408;  // how long reeling takes
    /* 0x40C */ float unk40C;  // how high the catch swings
    /* 0x410 */ float unk410;  // how fast it reels in
    /* 0x414 */ int unk414;    // score
    /* 0x418 */ const char* unk418;  // the whirlpool's name
    /* 0x41C */ Struct_80026CAC unk41C;  // the whirlpool
    /* 0x420 */ float unk420;  // the line's length
    /* 0x424 */ const char* unk424;  // the hook's name
    /* 0x428 */ Struct_80026CAC unk428;  // the hook
    /* 0x42C */ const char* unk42C;  // the line's name
    /* 0x430 */ const char* unk430;  // the rod's bone
    /* 0x434 */ const char* unk434;  // the rod's name
    /* 0x438 */ Struct_80026CAC unk438;  // the rod
    /* 0x43C */ float unk43C;            // how wide its lane is
    /* 0x440 */ Struct_80007C74 unk440;  // the hook's speed
    /* 0x44C */ float unk44C;            // gravity
    /* 0x450 */ float unk450;            // how close the hook has to get
    /* 0x454 */ Struct_80219850* unk454;  // the item caught
    /* 0x458 */ float unk458;             // the hook's height over the water
    /* 0x45C */ Struct_8001C9D4 unk45C[10];  // its animations
};

// Makes a fisher for o
Struct_8021397C* fn_8021397C(Struct_80021F3C* o, Struct_8021397C_Data* data);

// Registers the fisher's script functions
void fn_80217AE0(gmMachine* m);

#endif
