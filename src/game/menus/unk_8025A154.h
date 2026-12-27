#ifndef GAME_UNK_8025A154_H
#define GAME_UNK_8025A154_H

// The tally screen (unk_8025A154.cpp): the game system that shows the players' scores after a
// mini-game and the screens that follow. The names are made up.

#include "game/ui/unk_801F65A4.h"

class Struct_801F377C;
class Struct_801F4F98;
class Struct_80262F40;
class Struct_800477D4;
class Struct_800FF250;
class Struct_800D4C4C;
class Struct_802991A4;

// One player's column of the tally
struct Struct_80260914 {
    // 0x80260914
    Struct_80260914() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC[0] = 0;
        unkC[1] = 0;
        unkC[2] = 0;
        unk18 = 0;
        unk1C = false;
        unk24 = 0.0f;
    }

    /* 0x00 */ Struct_801E8300* unk0;  // the column
    /* 0x04 */ Struct_801F4F98* unk4;  // the head
    /* 0x08 */ Struct_801F377C* unk8;  // the score
    /* 0x0C */ Struct_801F4F98* unkC[3];  // the bars
    /* 0x18 */ Struct_801F377C* unk18;  // the name
    /* 0x1C */ bool unk1C;  // whether the medal has been given
    /* 0x20 */ int unk20;   // the medal
    /* 0x24 */ float unk24;  // the score shown
};

// The tally screen's widgets
struct Struct_8025A154_Widgets {
    Struct_8025A154_Widgets() {
        unkC8 = 0;
        unkCC = 0;
        unkD0 = 0;
        unkD4 = 0;
        unkA0 = 0;
        unkA4 = "";
        unkA8 = 0;
        unkAC = 0;
        unkBC = 0;
        unkB0 = 0;
        unkC0 = 0;
        unkC4 = 0;
        unkB4 = 0;
        unkB8 = 0;
    }

    /* 0x00 */ Struct_80260914 unk0[4];  // the players' columns
    /* 0xA0 */ Struct_801E1A2C* unkA0;   // the tally screen
    /* 0xA4 */ Struct_8009A2A8 unkA4;    // the screen shown before
    /* 0xA8 */ Struct_801F4F98* unkA8;   // the full background
    /* 0xAC */ Struct_801F4F98* unkAC;   // the board
    /* 0xB0 */ Struct_801F4F98* unkB0;   // the goal bar
    /* 0xB4 */ Struct_801F377C* unkB4;   // the role
    /* 0xB8 */ Struct_801F377C* unkB8;   // the role's points
    /* 0xBC */ Struct_801F377C* unkBC;   // the title
    /* 0xC0 */ Struct_801F377C* unkC0;   // the unlock message
    /* 0xC4 */ Struct_801F377C* unkC4;   // the tie message
    /* 0xC8 */ Struct_801F4F98* unkC8;   // the winner's head
    /* 0xCC */ Struct_801F377C* unkCC;   // the winner's name
    /* 0xD0 */ Struct_801F377C* unkD0;   // the winner's message
    /* 0xD4 */ Struct_800D4C4C* unkD4;   // the confetti movie
};

// The menu after the game
struct Struct_8025A154_Menu {
    Struct_8025A154_Menu() {
        unk0 = 0;
        unk4[0] = 0;
        unk4[1] = 0;
        unk4[2] = 0;
    }

    /* 0x00 */ Struct_80262F40* unk0;     // the menu
    /* 0x04 */ Struct_801E8300* unk4[3];  // its items
};

// The tally screen
class Struct_8025A154 : public Struct_8002A6E8 {
public:
    Struct_8025A154();
    virtual ~Struct_8025A154();
    // Makes the screens
    virtual bool fn_vt0C();
    // Steps the tally on
    virtual bool fn_vt10(float dt);
    // 0x80260944
    virtual bool fn_vt14(float dt) { return true; }
    virtual bool fn_vt18();

    // A player's score, in up to three parts; returns the total
    float fn_8025A3EC(Struct_800FF250* player, float* a, float* b, float* c);
    // The best score among the players, keeping the best one's name
    float fn_findBest();
    // Counts a player's score up; false when it has been reached
    bool fn_8025BC54(float dt, float max, float a, float b, float c, int player, bool skip);
    // Changes the state
    void fn_8025C974(int state);
    // Unlocks what winning the last game gives
    void fn_8025CCD0();
    // The saving state, its icon and its screens
    void fn_8025D060(float dt);
    void fn_8025D14C(float dt);
    bool fn_8025D30C();
    void fn_8025D5E0(bool show);
    void fn_8025D74C(float time);
    // The menu after the game: its state and its screens
    void fn_8025D818(float dt);
    bool fn_8025D948();
    // The unlock screen: its state and its screens
    void fn_8025DE58(float dt);
    bool fn_8025DF98();
    // The winner: its state and its widgets
    void fn_8025E548(float dt);
    bool fn_8025E9E0();
    // The system that saves the game
    Struct_802991A4* fn_8025EDB8() const;
    // Starts saving
    void fn_8025EDE0();
    // Goes on to what comes next
    void fn_8025EE04();
    // Leaves for the next screen
    void fn_8025F024();
    void fn_8025F064(int screen);
    // The menu's choices
    static void fn_8025F0A4(void* data);
    static void fn_8025F0C8(void* data);
    static void fn_8025F0EC(void* data);
    void fn_8025F110(int choice);
    // Resets for this game's scores, for all the games' scores and for the winner
    void fn_8025F610();
    void fn_8025F90C();
    void fn_8025FC20();
    // Shows and hides it
    void fn_8025FDD0();
    void fn_8025FE68();
    // Shows a medal's award (the kind of it)
    void fn_8025FEEC(int kind);
    // Gives the medals by this game's scores or by all the games'
    void fn_8025FF04(bool current);
    // Starts the counting sound, and stops it (playing a sting)
    void fn_80260378();
    void fn_802603F8(bool sting, bool end);
    // Plays the winner's line
    void fn_802604EC();
    // Works out what comes after this game
    void fn_8026061C();
    bool fn_802608C0();

    /* 0x18 */ int unk18;    // the state
    /* 0x1C */ int unk1C;    // the state's step
    /* 0x20 */ bool unk20;   // the counting is done
    /* 0x21 */ bool unk21;   // skip
    /* 0x22 */ bool unk22;   // saving
    /* 0x24 */ float unk24;  // the state's time
    /* 0x28 */ Struct_801F65A4* unk28;
    /* 0x2C */ Struct_8025A154_Widgets unk2C;
    /* 0x104 */ Struct_801E1A2C* unk104;  // the save's screens
    /* 0x108 */ Struct_801E1A2C* unk108;
    /* 0x10C */ bool unk10C;
    /* 0x110 */ Struct_801E1A2C* unk110;  // the menu's screens
    /* 0x114 */ Struct_801E1A2C* unk114;
    /* 0x118 */ int unk118;
    /* 0x11C */ Struct_8025A154_Menu unk11C;
    /* 0x12C */ bool unk12C;
    /* 0x130 */ Struct_801E1A2C* unk130;  // the unlock screens
    /* 0x134 */ Struct_801E1A2C* unk134;
    /* 0x138 */ Struct_801F377C* unk138;
    /* 0x13C */ Struct_801F377C* unk13C;
    /* 0x140 */ bool unk140;
    /* 0x144 */ int unk144;  // the save's state
    /* 0x148 */ Struct_800477D4* unk148;  // the counting sound
    // Whether the tie break is over, who won it, and whether to show the unlock screen at the end
    /* 0x14C */ bool unk14C;
    /* 0x150 */ Struct_8009A2A8 unk150;
    /* 0x154 */ int unk154;  // the medal awarded
    /* 0x158 */ bool unk158;
    /* 0x15C */ Struct_8009A2A8 unk15C;  // the winner
    /* 0x160 */ bool unk160;
    /* 0x164 */ int unk164;   // the next screen
    /* 0x168 */ bool unk168;  // a group of games is over
    /* 0x169 */ bool unk169;  // the save's icon is made
    /* 0x16C */ float unk16C;
    /* 0x170 */ float unk170;
    /* 0x174 */ bool unk174;
    /* 0x175 */ bool unk175;
    /* 0x178 */ int unk178;
    /* 0x17C */ bool unk17C;  // tied
    /* 0x180 */ int unk180;
};

#endif
