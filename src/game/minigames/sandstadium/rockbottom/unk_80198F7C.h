#ifndef GAME_UNK_80198F7C_H
#define GAME_UNK_80198F7C_H

#include "engine/unk_types.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/sound/unk_80047788.h"
#include "game/players/unk_800BE874.h"

// Rock Bottom: The player's part (unk_80198F7C.cpp): it plays the player's instrument from the
// buttons, or by itself. Placeholder names throughout.

class Struct_80195B74;
struct Struct_801956F0_Instrument;
struct Struct_801956F0_Note;
struct Struct_801956F0_Sound;

// The player part's own settings
struct Struct_80198178_Setup {
    /* 0x00 */ int unk0;  // the instrument
    /* 0x04 */ float unk4;
    /* 0x08 */ const char* unk8;  // the curve of the computer player's timing error
    /* 0x0C */ const char* unkC;  // the curve of its accuracy
    /* 0x10 */ float unk10;
};

// What the player part is made from
struct Struct_80198178_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ Struct_80198178_Setup unkC4;
};

// The music game's player part
class Struct_80198178 : public Struct_800BE874 {
public:
    // In fn_80199030
    Struct_80198178() {
        // NON-MATCHING: first draft
        unk9CC = 0;
        unk9D0 = 0;
        unk9D4 = 0;
        unk9DC = -1;
        unk9F0 = 0;
        unk9F4 = 0;
        unk9EC = 0;
        unkA01 = false;
        unkA02 = false;
        unkA10 = 0.2f;
        unkA14 = 0.2f;
        unkA28 = 0.0f;
        unkA2C = 1.0f;
        unkA30 = 0;
        unkA34 = 0;
    }
    virtual ~Struct_80198178();
    // Picks its animation
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt18();
    virtual float fn_vt4C();
    virtual float fn_vt50();
    // Its animations (and how many)
    virtual Struct_8001C9D4* fn_vt54(int* count);
    // Names the animations
    virtual void fn_vt58();

    // Reads its settings
    void fn_80199140(Struct_80198178_Setup* setup);
    // Gets ready to play stage's song
    void fn_801992CC(Struct_80195B74* stage);
    // Starts playing
    void fn_801994D0();
    // Stops
    void fn_80199514();
    // Plays animation anim
    void fn_80199568(unsigned int anim);
    // Plays the idle animation
    void fn_801995CC();
    // Mutes the instrument
    void fn_801995D8();
    // The buttons the computer player presses
    unsigned int fn_80199628();
    // Plays the song on by one frame
    void fn_80199A3C();

    /* 0x39C */ Struct_8001C9D4 unk39C[33];  // idle, 30 playing, win and lose
    /* 0x9CC */ int unk9CC;  // 0 idle, 1 ready, 2 playing
    /* 0x9D0 */ unsigned int unk9D0;  // the animation playing
    /* 0x9D4 */ unsigned int unk9D4;  // the next animation change
    /* 0x9D8 */ int unk9D8;
    /* 0x9DC */ int unk9DC;  // the instrument
    /* 0x9E0 */ int unk9E0;  // which place it's in (from 1)
    /* 0x9E4 */ float unk9E4;
    /* 0x9E8 */ float unk9E8;  // the instrument's volume
    /* 0x9EC */ Struct_800477D4* unk9EC;  // the instrument's sound
    /* 0x9F0 */ Struct_80195B74* unk9F0;  // the stage
    /* 0x9F4 */ Struct_801956F0_Instrument* unk9F4;
    /* 0x9F8 */ Struct_80009A94<Struct_801956F0_Note>* unk9F8;  // the notes
    /* 0x9FC */ Struct_80009A94<Struct_801956F0_Sound>* unk9FC;  // the animation changes
    /* 0xA00 */ bool unkA00;  // holding a long note
    /* 0xA01 */ bool unkA01;  // the sound is ready
    /* 0xA02 */ bool unkA02;  // muted
    /* 0xA04 */ unsigned int unkA04;  // the buttons held
    /* 0xA08 */ unsigned int unkA08;  // the next note
    /* 0xA0C */ unsigned int unkA0C;  // the buttons pressed for it
    /* 0xA10 */ float unkA10;  // how early a press can be
    /* 0xA14 */ float unkA14;  // how late
    /* 0xA18 */ int unkA18;  // the computer player's state
    /* 0xA1C */ float unkA1C;  // when it acts next
    /* 0xA20 */ unsigned int unkA20;  // its next note
    /* 0xA24 */ unsigned int unkA24;  // its buttons
    /* 0xA28 */ float unkA28;  // its timing error
    /* 0xA2C */ float unkA2C;  // its accuracy
    /* 0xA30 */ Struct_8002A578* unkA30;
    /* 0xA34 */ Struct_8002A578* unkA34;
    /* 0xA38 */ float unkA38;
};

// Makes a player part for o from its settings
Struct_80198178* fn_80199030(Struct_80021F3C* o, Struct_80198178_Setup* setup);

#endif
