#ifndef GAME_UNK_8018D6C4_H
#define GAME_UNK_8018D6C4_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "game/players/unk_800BE874.h"

// Rope Burn: The climber's behaviour part (unk_8018D6C4.cpp). Placeholder names throughout.

class gmMachine;
class Struct_800477D4;

// What the climber's part is made from
struct Struct_8018D6C4_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ const char* unkDC;
    /* 0xE0 */ const char* unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
    /* 0xF4 */ int unkF4;
    /* 0xF8 */ float unkF8;
    /* 0xFC */ int unkFC;
};

// How the climber climbs and jumps, and what it's doing
struct Struct_8018D6C4_State {
    Struct_8018D6C4_State();
    // How high a jump reaches
    float fn_jumpHeight() const {
        float t = 0.5f * unk40;
        float height = fabsf(0.5f * unk14 * (t * t));
        height = 2.0f + height;
        height += unk48;
        return height;
    }

    /* 0x00 */ const char* unk0;  // the name of the object the camera is kept by
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ float unk8;  // the speed up
    /* 0x0C */ float unkC;  // the speed down
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;  // gravity
    /* 0x18 */ float unk18;  // how far below and above the camera's object may be
    /* 0x1C */ float unk1C;
    /* 0x20 */ Struct_80007C74 unk20;  // where it started
    /* 0x2C */ const char* unk2C[2];  // the winches' names
    /* 0x34 */ Struct_80026CAC unk34[2];
    /* 0x3C */ float unk3C;  // the climbing height
    /* 0x40 */ float unk40;  // how long a jump takes
    /* 0x44 */ float unk44;  // how long a fall takes
    /* 0x48 */ float unk48;
    /* 0x4C */ float unk4C;  // the fastest fall
    /* 0x50 */ int unk50;
    /* 0x54 */ bool unk54;  // in a ledge zone
    /* 0x55 */ bool unk55;  // moved by a script
    /* 0x58 */ int unk58;  // what it's doing
    /* 0x5C */ float unk5C;  // the speed
    /* 0x60 */ int unk60;  // which rope it's on
    /* 0x64 */ int unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ bool unk6C;
    /* 0x6D */ bool unk6D;  // at the end of the rope
    /* 0x6E */ bool unk6E;
    /* 0x6F */ bool unk6F;  // at the top
    /* 0x70 */ bool unk70;  // at the bottom
    /* 0x74 */ float unk74;  // the jump's speed
    /* 0x78 */ int unk78;  // the jump's phase
    /* 0x7C */ float unk7C;
    /* 0x80 */ int unk80;
    /* 0x84 */ int unk84;
    /* 0x88 */ float unk88;
};

// The ledges the climber keeps clear of
struct Struct_8018D6C4_Ledges {
    Struct_8018D6C4_Ledges();
    // Whether there's a ledge near p, reaching d above (below if d is negative)
    bool fn_ledgeAt(const Struct_80007C74& p, float d) const;

    /* 0x00 */ float unk0;  // until the next ledge test
    /* 0x04 */ Struct_80009A94<Struct_80007C74> unk4;  // the ledges
    /* 0x14 */ Struct_80009A94<Struct_80007C74> unk14;  // their sizes
    /* 0x24 */ bool unk24;
    /* 0x25 */ bool unk25;
};

// The climber's behaviour part: it climbs up and down winch ropes and jumps between them
class Struct_8018D6C4 : public Struct_800BE874 {
public:
    Struct_8018D6C4();
    virtual ~Struct_8018D6C4();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // 0x8019022C
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 6;
        return unk428;
    }
    // Names the animations
    virtual void fn_vt58();

    // Changes what it's doing (0 climbing, 1 jumping, 2 falling off)
    void fn_8018DB3C(int state);
    // Climbs
    void fn_8018DD14(float dt);
    // Jumps to the other rope
    void fn_8018E17C(float dt);
    // Falls off
    void fn_8018E814(float dt);
    // Sets the climbing animation
    void fn_8018EAE8(Struct_80021F3C* o, Struct_8001DA18* e);
    // Moves the climber along the rope it's on
    void fn_8018EB90(bool move, float dt);
    // Keeps the camera near the climber
    void fn_8018EE2C();
    // Works out what the pad's doing when nothing steers it
    void fn_8018EF98(float dt);
    // Plays the climbing sounds
    void fn_8018F644();
    // Runs the script function name of the object
    void fn_8018F8B4(const char* name);

    /* 0x39C */ Struct_8018D6C4_State unk39C;
    /* 0x428 */ Struct_8001C9D4 unk428[6];
    /* 0x548 */ Struct_8018D6C4_Ledges unk548;
    /* 0x570 */ Struct_800477D4* unk570;  // the sounds
    /* 0x574 */ Struct_800477D4* unk574;
};

// Makes a climber's part for o from its data
Struct_8018D6C4* fn_8018D780(Struct_80021F3C* o, Struct_8018D6C4_Data* data);
// Registers the scripts' functions for it
void fn_801901E4(gmMachine* a_machine);
// The scripts' functions
int fn_8018FAE4(class gmThread* a_thread);
int fn_8018FBB4(class gmThread* a_thread);
int fn_8018FD70(class gmThread* a_thread);
int fn_80190050(class gmThread* a_thread);
int fn_80190120(class gmThread* a_thread);

#endif
