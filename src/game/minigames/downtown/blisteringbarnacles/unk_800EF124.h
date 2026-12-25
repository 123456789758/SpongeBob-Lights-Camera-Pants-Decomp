#ifndef GAME_UNK_800EF124_H
#define GAME_UNK_800EF124_H

#include "game/players/unk_800BE874.h"

// Blistering Barnacles: The character on the pulley (unk_800EF124.cpp): the part that runs the bot
// or the player: walking, taking hold of a plate, pulling it up and down, and scraping. Placeholder
// names throughout.

class gmMachine;
class gmThread;
class Struct_80029550;
class Struct_800331EC;

// What the character's part is made from: its data's own part, after what every character's has
struct Struct_800EF1A8_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x64];
    // The name of the apparatus's object, how far the character can reach, and how long it is
    // between its turns
    /* 0xC4 */ const char* unkC4;
    /* 0xC8 */ float unkC8;
    /* 0xCC */ float unkCC;
    // Where it scrapes (relative to the bone), how far, and the bone
    /* 0xD0 */ float unkD0;
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ float unkD8;
    /* 0xDC */ const char* unkDC;
    // How far above and below it the plate can be, and the highest one
    /* 0xE0 */ float unkE0;
    /* 0xE4 */ float unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ float unkEC;
    /* 0xF0 */ float unkF0;
};

// What the character's part has from its data about the apparatus, its reach and its scraping, and
// the scrape it's doing
struct Struct_800EF1A8_Reach {
    Struct_800EF1A8_Reach();
    // The name of the apparatus's object, and a handle to it
    /* 0x00 */ const char* unk0;
    /* 0x04 */ Struct_80026CAC unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    // The bone it scrapes with
    /* 0x20 */ const char* unk20;
    // How much longer the scrape takes, and whether it hasn't hit yet
    /* 0x24 */ float unk24;
    /* 0x28 */ bool unk28;
};

// What the bot keeps: how it gets at a barnacle, its timers, and the barnacle it's after
struct Struct_800EF1A8_Bot {
    Struct_800EF1A8_Bot();
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
    // The object it follows
    /* 0x24 */ Struct_80026CAC unk24;
    /* 0x28 */ bool unk28;
    /* 0x29 */ bool unk29;
};

// The part that runs a character on the pulley. It has three states: 0 walks, steered by a pad
// (or by itself), 1 hangs on a plate and pulls it up and down, 2 scrapes the hull. It keeps the
// object of the apparatus, the animations it plays and how it moves.
class Struct_800EF1A8 : public Struct_800BE874 {
public:
    Struct_800EF1A8();
    virtual ~Struct_800EF1A8();
    // Steps it on by dt
    virtual void fn_vt2C(float dt);
    // Switches it on: finds the apparatus
    virtual bool fn_vt14();
    // Releases it
    virtual void fn_vt0C();
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    // Names the animations it plays
    virtual void fn_vt58();

    // Goes to a state, setting the mover up for it
    void fn_800EF510(int state);
    // Steps state 0, 1 and 2 on
    void fn_800EF824(float dt);
    void fn_800F0CDC(float dt);
    void fn_800F0D44(float dt);
    // Steps the bot on when it's walking: whichever the other character is, when that's a bot too,
    // and when it's steered by a pad
    void fn_800F14AC(float dt);
    void fn_800F1600(float dt);
    void fn_800F23F4(float dt);
    // Blends the walk animations by how fast it goes, and starts the pulley animations
    void fn_800F37B4(Struct_80031DC8* mover, Struct_8001DA18* anim);
    // Moves the object on, and works out whether it's at a plate's rope
    void fn_800F39BC(float dt);

    // Speeds it up (to top at most) and slows it down
    void fn_speedUp(Struct_800331EC* mover, const float& top, float dt);
    void fn_slowDown(Struct_800331EC* mover, float dt);
    // Moves the object by d
    void fn_moveBy(const Struct_80007C74& d);
    // The bot walks on from pos away from the character at otherX, or stops and turns away from it
    void fn_walkAway(Struct_800331EC* mover, const Struct_80007C74& pos, float otherX, float dt);
    void fn_faceAway(Struct_80021F3C* o, Struct_800331EC* mover, const Struct_80007C74& pos,
                     float otherX, float dt, Struct_80007C74* dir);
    // The bot pulls its plate to level the apparatus
    void fn_pullLevel(float tilt, const Struct_80007C74& dir);
    // The bot goes to the barnacle it's after
    void fn_goToBarnacle(Struct_80021F3C* o, Struct_800331EC* mover, Struct_80021F3C* barnacle,
                         float dt);
    // The bot leans to where there are more barnacles
    void fn_lean(int above, int below);

    // The state
    /* 0x39C */ int unk39C;
    // Which of the plates (the right one if set) it hangs on, whether it has just started to pull
    // and has just let go
    /* 0x3A0 */ bool unk3A0;
    /* 0x3A1 */ bool unk3A1;
    /* 0x3A2 */ bool unk3A2;
    /* 0x3A3 */ bool unk3A3;
    /* 0x3A4 */ float unk3A4;
    /* 0x3A8 */ float unk3A8;
    // How much of its grip it has
    /* 0x3AC */ float unk3AC;
    /* 0x3B0 */ float unk3B0;
    /* 0x3B4 */ int unk3B4;
    /* 0x3B8 */ bool unk3B8;
    /* 0x3B9 */ bool unk3B9;
    // Its settings and its scraping, and the bot's own state
    /* 0x3BC */ Struct_800EF1A8_Reach unk3BC;
    // Its animations: idle, walk, run, turn, jump, pulley left up and down, pulley right up and
    // down, and scrape
    /* 0x3E8 */ Struct_8001C9D4 unk3E8[10];
    /* 0x5C8 */ Struct_800EF1A8_Bot unk5C8;
    // Where it started
    /* 0x5F4 */ float unk5F4;
    /* 0x5F8 */ float unk5F8;
    /* 0x5FC */ float unk5FC;
};

// Makes the character's part for o
Struct_800EF1A8* fn_800EF1A8(Struct_80021F3C* o, Struct_80022270* data);

// The scripts' function for the player, and registering it
int fn_800F4D78(gmThread* a_thread);
void fn_800F4E5C(gmMachine* a_machine);

#endif
