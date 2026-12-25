#ifndef GAME_UNK_800C5BDC_H
#define GAME_UNK_800C5BDC_H

// The game's start-up and top level state (unk_800C5BDC.cpp): the tables of mini-games and
// characters, the interface's sounds, the screens, loading and the game's data. Placeholder names
// throughout.

#include "engine/world/unk_80061BC0.h"

// What the menus' navigation keeps: what's been pressed, how long the stick's been held, how long
// it's been since a button was pressed, which pad it reads, what the stick was last held in, and
// which pads it reads
struct Struct_800C7EFC_Nav {
    // Nothing pressed, any pad, all four read
    Struct_800C7EFC_Nav() {
        unk0 = 0;
        unk10 = 0;
        unk4 = 0.0f;
        unk8 = 0.0f;
        unkC = -1;
        unk15 = true;
        unk11[0] = unk11[1] = unk11[2] = unk11[3] = true;
        unk16 = false;
    }
    // Whether a button was pressed, whatever the input lock
    // NON-MATCHING: first draft
    bool fn_pressed(int bit) {
        int old = unkC;
        unkC = 4;
        bool pressed = fn_down(bit);
        unkC = old;
        return pressed;
    }
    // Whether a button was pressed
    // NON-MATCHING: first draft
    bool fn_down(int bit) {
        if (!unk15) {
            return false;
        }
        return (unk0 >> bit) & 1;
    }
    // The same, testing the button's bit
    // NON-MATCHING: first draft
    bool fn_isDown(int bit) { return unk15 ? (unk0 & (1 << bit)) != 0 : false; }
    // Sets whether a pad is read
    // NON-MATCHING: first draft
    void fn_setPad(int pad, bool on) {
        if (pad >= 0 && pad < 4) {
            unk11[(unsigned int)pad] = on;
        }
    }

    /* 0x00 */ int unk0;   // the buttons pressed
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ int unkC;   // the input lock
    /* 0x10 */ unsigned char unk10;  // the direction (1 up, 2 down, 3 left, 4 right)
    /* 0x11 */ bool unk11[4];  // which pads are read
    /* 0x15 */ bool unk15;  // whether they're read
    /* 0x16 */ bool unk16;
};
extern Struct_800C7EFC_Nav lbl_804C30D8;

// Ends the level's demonstration: asked for, cut short, and the time since (unk_800C5BDC.cpp)
extern bool lbl_804E69B0;
extern bool lbl_804E69B1;
extern float lbl_804E69B4;

// The screens' base: a list of systems, with a flag for whether it's running
class Struct_800C8D3C : public Struct_80061FC8 {
public:
    Struct_800C8D3C() { unkC = true; }
    // 0x800C8D3C
    virtual ~Struct_800C8D3C() {}
    // Which kind of screen it is
    virtual int fn_vt20() = 0;

    /* 0x0C */ bool unkC;
};

// The mini-games: their names and what they're called, each one's picture and what it's for
struct Struct_80397438 {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ char unk20[0x40];
    /* 0x60 */ char unk60[0x20];
    /* 0x80 */ char unk80[0x20];
    /* 0xA0 */ char unkA0[0x20];
    /* 0xC0 */ char unkC0[0x20];
    /* 0xE0 */ int unkE0;
    /* 0xE4 */ int unkE4;
    /* 0xE8 */ float unkE8;
    /* 0xEC */ int unkEC;
    /* 0xF0 */ char unkF0[0x20];
};

// The characters the players pick
struct Struct_80399968 {
    /* 0x00 */ char unk0[0x40];
    /* 0x40 */ char unk40[0x20];
    /* 0x60 */ char unk60[0x20];
};

// The characters in the cut scenes: their names and what they say in each
struct Struct_80399C68 {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ char unk20[0x20];
    /* 0x40 */ char unk40[0x20];
    /* 0x60 */ char unk60[0x20];
    /* 0x80 */ char unk80[0x60];
};

// The mini-games (the name's at 0), the characters and the cut scene characters, the number of
// each, and which one has the name (-1 if none)
Struct_80397438* fn_800C5BDC(int i);
int fn_800C5BF0(const char* name);
int fn_800C5C64();
Struct_80399968* fn_800C5C6C(int i);
int fn_800C5C80();
int fn_800C5C88(const char* name);
Struct_80399C68* fn_800C5CFC(int i);
int fn_800C5D10();

// Plays an interface sound by name, or by number
void fn_800C5D18(const char* name);
void fn_800C5D90(int i);

// Starts the game up, steps it on by dt, and shuts it down
bool fn_800C5DF0();
void fn_800C746C(float dt);
void fn_800C75C4();

// Switches to a screen, loads the common files and a level's, lets go of them, and has the screen
// load a level's data
bool fn_800C76C8(int slot);
bool fn_800C7B8C(int level);
bool fn_800C7CF4();
bool fn_800C7D70(int level);

// Moves the menus' navigation on by dt
bool fn_800C7EFC(Struct_800C7EFC_Nav* nav, float dt);

// Saves the game's data, loads it, and saves it as it is
bool fn_800C8548();
bool fn_800C85C8();
bool fn_800C8668();

// What the interface object shows, and shows it for the save game
void fn_800C86D0(int game);
void fn_800C89F4(int game);

// Whether the game's idle
bool fn_800C8A34(bool all);

// Reads a character's key as single bytes
void fn_800C8AB4(const char* name, char* out);

// The string of id 997-1 read from the boot file (empty until it's read), and sets it
const char* fn_800C8B94();
void fn_800C8B9C(const char* code);

// Whether the mini-game is one of the four the game is picky about, and one of the last two
bool fn_800C8BA4(const char* name);
bool fn_800C8C24(const char* name);

#endif
