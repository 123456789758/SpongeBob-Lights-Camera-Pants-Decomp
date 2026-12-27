#ifndef GAME_UNK_801A5D60_H
#define GAME_UNK_801A5D60_H

#include "game/players/unk_800BE874.h"
#include "game/minigames/goolagoon/weightandsea/unk_8019D8E4.h"
#include "game/minigames/goolagoon/weightandsea/unk_801A23D0.h"

// Weight & Sea: The player part (unk_801A5D60.cpp), with the parts of the other game classes it
// uses. Placeholder names throughout.

class gmMachine;
class gmThread;
class Struct_801A5D60;

class Struct_800331EC;

// What the player's made from: the data of the part it's based on, then the names it needs
struct Struct_801A5D60_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the weight station's object
    /* 0xC8 */ const char* unkC8;  // the zone's object
    /* 0xCC */ const char* unkCC;  // the second zone's object
    /* 0xD0 */ const char* unkD0;
    /* 0xD4 */ const char* unkD4;
    /* 0xD8 */ const char* unkD8;
    /* 0xDC */ float unkDC;  // how far through the grab animation the weight's taken
    /* 0xE0 */ float unkE0;  // the same for dropping it
    /* 0xE4 */ float unkE4;  // the same for loading it
};

// The objects the player keeps track of
struct Struct_801A5D60_Handles {
    Struct_801A5D60_Handles() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
    }
    /* 0x00 */ Struct_80026CAC unk0;  // the weight station
    /* 0x04 */ Struct_80026CAC unk4;  // the lifting machine's zone
    /* 0x08 */ Struct_80026CAC unk8;  // the second zone
};

// The player of the weight-lifting minigame: what it's doing (0 walking about, 1 walking by the
// scripts, 2 grabbing a weight, 3 dropping it, 4 loading it on the machine, 5 lifting), the
// weight it carries and the sixteen animations it plays. It's 0x71C bytes.
class Struct_801A5D60 : public Struct_800BE874 {
public:
    Struct_801A5D60();
    virtual ~Struct_801A5D60();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // 0x801AB764
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 16;
        return unk41C;
    }
    // Names its animations
    virtual void fn_vt58();

    // Changes what it's doing
    void fn_801A60C8(int state);
    // Walking about with the pad
    void fn_801A62E8(float dt);
    // Walking by the scripts
    void fn_801A7044(float dt);
    // Grabbing a weight
    void fn_801A70B4(float dt);
    // Dropping it
    void fn_801A7520(float dt);
    // Loading it on the machine
    void fn_801A7840(float dt);
    // Lifting
    void fn_801A8094(float dt);
    // Walking about by itself (the computer's player)
    void fn_801A8C48(float dt);
    // Sets the walking and carrying animations' weights
    void fn_801A9FA4(Struct_800331EC* mover, Struct_8001DA18* anim);
    // Tell the object's script something happened
    void fn_801AA2B8(const char* event);
    void fn_801AA4E8(const char* event, Struct_80021F3C* a);
    void fn_801AA7A8(const char* event, Struct_80021F3C* a, int n);
    void fn_801AAAA8(const char* event, Struct_80021F3C* a, Struct_80021F3C* b);
    void fn_801AAE10(const char* event, Struct_80021F3C* a, Struct_80021F3C* b, int n);

    /* 0x39C */ int unk39C;  // what it's doing
    /* 0x3A0 */ Struct_801A5D60_Handles unk3A0;
    /* 0x3AC */ const char* unk3AC;  // the zone's object's name
    /* 0x3B0 */ const char* unk3B0;  // the second zone's object's name
    /* 0x3B4 */ const char* unk3B4;  // the weight station's object's name
    /* 0x3B8 */ float unk3B8;  // how much the weight carried slows it
    /* 0x3BC */ Struct_80007C74 unk3BC;  // where the weight was grabbed
    /* 0x3C8 */ int unk3C8;  // the weight's size
    /* 0x3CC */ int unk3CC;  // the zone (-1 if not known)
    /* 0x3D0 */ bool unk3D0;  // whether it's carrying a weight
    /* 0x3D1 */ bool unk3D1;  // whether it's in the zone
    /* 0x3D4 */ const char* unk3D4;
    /* 0x3D8 */ const char* unk3D8;
    /* 0x3DC */ const char* unk3DC;
    /* 0x3E0 */ float unk3E0;
    /* 0x3E4 */ float unk3E4;
    /* 0x3E8 */ float unk3E8;
    /* 0x3EC */ int unk3EC;  // the step of the grab
    /* 0x3F0 */ int unk3F0;  // the step of the drop
    /* 0x3F4 */ int unk3F4;  // the step of the load
    /* 0x3F8 */ int unk3F8;  // the zone it's loading
    /* 0x3FC */ int unk3FC;  // the step of the lift
    /* 0x400 */ int unk400;  // the zone it's lifting at
    /* 0x404 */ float unk404;  // the boost bar's level
    /* 0x408 */ float unk408;  // which way it's going
    /* 0x40C */ float unk40C;  // the level it was stopped at
    /* 0x410 */ int unk410;  // how many times it's gone down
    /* 0x414 */ float unk414;  // where the computer stops it
    /* 0x418 */ float unk418;  // how long it's been closing in
    /* 0x41C */ Struct_8001C9D4 unk41C[16];
};

// Makes the player for o
Struct_801A5D60* fn_801A5DE4(Struct_80021F3C* o, Struct_801A5D60_Data* data);
// Registers the player's functions
void fn_801AB71C(gmMachine* a_machine);
// The player functions' bindings
int fn_801AB1B8(gmThread* a_thread);
int fn_801AB3E4(gmThread* a_thread);
int fn_801AB4B0(gmThread* a_thread);
int fn_801AB650(gmThread* a_thread);

#endif
