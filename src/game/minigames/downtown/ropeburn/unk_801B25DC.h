#ifndef GAME_UNK_801B25DC_H
#define GAME_UNK_801B25DC_H

#include "game/players/unk_800BE874.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/animation/unk_8001C9D4.h"

class gmMachine;
class gmThread;
class Struct_800331EC;
class Struct_8001DA18;

// Rope Burn: The battery carrier's behaviour part (unk_801B25DC.cpp): it walks its player about the
// winch puzzle, steered by a pad or by itself, picking up batteries and putting them in the
// winches' sockets, with its animations and the scripts' functions for it. Placeholder names
// throughout.

// What the behaviour part is made from (the object type's data)
struct Struct_801B2660_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the manager's name
    /* 0xC8 */ const char* unkC8;  // the bone a battery is carried on
};

// The behaviour part
class Struct_801B2660 : public Struct_800BE874 {
public:
    Struct_801B2660();
    virtual ~Struct_801B2660();
    // Releases it
    virtual void fn_vt0C();
    // Joins the manager
    virtual bool fn_vt14();
    virtual void fn_vt18();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // 0x801B54A8
    // Its animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 8;
        return unk39C;
    }
    // Names the animations
    virtual void fn_vt58();

    // Walking about, steered by its pad or by itself
    void fn_801B2B08(float dt);
    // Standing while the script has it
    void fn_801B37B8();
    // Picking a battery up
    void fn_801B3820();
    // Chooses where to go when no pad steers it
    void fn_801B3C08(float dt);
    // Plays the animations for how it's moving
    void fn_801B464C(Struct_800331EC* mover, Struct_8001DA18* anim);
    // Calls its script's function of the name, with no parameters, a flag or an object
    void fn_801B4A24(const char* name);
    void fn_801B4C54(const char* name, int b);
    void fn_801B4EAC(const char* name, Struct_80021F3C* other);
    // Switches between walking about (0), the script (1) and picking up (2)
    void fn_setState(int state);
    // Steps it towards p, smoothing out sudden turns
    void fn_stepAside(Struct_800331EC* mover, const Struct_80007C74& p, float dt);

    /* 0x39C */ Struct_8001C9D4 unk39C[8];  // idle, walk, run, turn, battery idle, move, turn, grab
    /* 0x51C */ int unk51C;
    /* 0x520 */ const char* unk520;  // the manager's name
    /* 0x524 */ Struct_80026CAC unk524;  // the manager
    /* 0x528 */ const char* unk528;  // the bone a battery is carried on
    /* 0x52C */ int unk52C;
    /* 0x530 */ Struct_80104D88_Matrix unk530;  // where it started
    /* 0x570 */ unsigned int unk570;  // which of the two winches it goes to
    /* 0x574 */ int unk574;  // the colour of the battery it's carrying (-1 if none)
    /* 0x578 */ int unk578[2];
    /* 0x580 */ int unk580;  // the state
    /* 0x584 */ int unk584;  // how far into picking up
    /* 0x588 */ int unk588;  // the colour it's after (-1 if none)
    /* 0x58C */ bool unk58C;  // whether it's taking its battery back
};

// The behaviour part of o, set up from its data
Struct_801B2660* fn_801B2660(Struct_80021F3C* o, Struct_801B2660_Data* data);
// Registers the scripts' functions for it
void fn_801B5458(gmMachine* a_machine);

#endif
