#ifndef GAME_UNK_8026FD28_H
#define GAME_UNK_8026FD28_H

// The mini-game select screen's module (unk_8026FD28.cpp): the carousel of mini-game thumbnails,
// the clapper boards for the games picked for a tournament and the talent scout's random pick. The
// names are made up.

#include "game/ui/unk_801E47AC.h"

class Struct_80023FF8;
class Struct_801F4F98;
class Struct_801F377C;
class Struct_801F65A4;
class Struct_80262414;
class Struct_80262F40;
struct Struct_80397438;

// A thumbnail of the carousel: its sprites and the game it shows
struct Struct_8027264C {
    Struct_8027264C() : unk0(0), unk4(0), unk8(0), unkC(0) {}

    /* 0x00 */ Struct_801F4F98* unk0;  // the game's picture
    /* 0x04 */ Struct_801F4F98* unk4;  // the padlock over it
    /* 0x08 */ Struct_801F4F98* unk8;  // the highlight's border
    /* 0x0C */ Struct_801F4F98* unkC;  // the tournament's gold fill
    /* 0x10 */ Struct_80397438* unk10;  // the game
};

// A clapper board for a game picked for the tournament
struct Struct_802765B4 {
    // 0x802765B4
    Struct_802765B4() : unk0(0), unk4(0), unk8(0) {}

    /* 0x00 */ Struct_801F4F98* unk0;  // the board
    /* 0x04 */ Struct_801F4F98* unk4;  // the game's picture on it
    /* 0x08 */ Struct_80397438* unk8;  // the game
};

// The magnifier over the middle thumbnail
struct Struct_8026FD28_Magnifier {
    Struct_8026FD28_Magnifier()
    {
        unk0 = 0;
        unk4[0] = 0;
        unk4[1] = 0;
        unkC[0] = 0;
        unkC[1] = 0;
        unk14 = 0;
    }

    /* 0x00 */ Struct_801F4F98* unk0;     // its background
    /* 0x04 */ Struct_801F4F98* unk4[2];  // the magnified pictures (one slides in)
    /* 0x0C */ Struct_801F4F98* unkC[2];  // and their padlocks
    /* 0x14 */ unsigned char unk14;       // which of the two is shown
};

// The menu's widgets, and where its carousel is
struct Struct_8026FD28_Menu {
    Struct_8026FD28_Menu()
    {
        unk0 = 0;
        unk4 = 0;
        unk18 = 0;
        unk1C = 0;
        unk94 = 0;
        unkB0 = 0;
        unkB4 = 3;
        unkB8 = 1;
        unkAC = Struct_8009A2A8::fn_empty();
        unk98 = 0;
        unk9C = 0;
        unkA0 = 0;
        unkA4 = 0;
        unkA8 = 0;
    }

    /* 0x00 */ Struct_801E1A2C* unk0;   // the screen
    /* 0x04 */ Struct_80262F40* unk4;   // the carousel's menu
    /* 0x08 */ Struct_80009A94<Struct_8027264C*> unk8;  // the thumbnails
    /* 0x18 */ Struct_801F4F98* unk18;   // the highlight's frame
    /* 0x1C */ Struct_80262414* unk1C;   // the titles
    /* 0x20 */ Struct_80009A94<Struct_801E8300*> unk20;  // the title texts
    /* 0x30 */ Struct_80009A94<char*> unk30;        // the games picked for the tournament
    /* 0x40 */ Struct_802765B4 unk40[5];  // their clapper boards
    /* 0x7C */ Struct_8026FD28_Magnifier unk7C;  // the magnifier over the middle one
    /* 0x94 */ Struct_801F377C* unk94;   // the game's description
    /* 0x98 */ Struct_801F377C* unk98;   // "High Score"
    /* 0x9C */ Struct_801F377C* unk9C;   // the high score
    /* 0xA0 */ Struct_801F377C* unkA0;   // the pick prompt
    /* 0xA4 */ Struct_801F377C* unkA4;   // the start prompt
    /* 0xA8 */ Struct_801F377C* unkA8;   // the other prompt
    /* 0xAC */ Struct_8009A2A8 unkAC;    // the menu's state last seen
    /* 0xB0 */ int unkB0;                // the first thumbnail shown
    /* 0xB4 */ int unkB4;                // the game in the middle (its place in the list)
    /* 0xB8 */ unsigned char unkB8;      // which way the carousel turned (0 back, 1 on)
};

// The mini-game select's module ("LevelSelectModule")
class Struct_8026FD28 : public Struct_8002A6E8, public Struct_8006C9A0 {
public:
    Struct_8026FD28();
    virtual ~Struct_8026FD28();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual void fn_vt1C(bool pause);
    // The original's overrides the base's fn_vt20, which takes no argument in unk_801E2EF4.h
    virtual void fn_vt20(bool show);

    // Takes the HUD it's to draw on
    void fn_80270580(Struct_801F65A4* hud);
    // Takes the last picked game back
    void fn_802705E4();
    // Picks a game for the tournament
    void fn_pick(Struct_80397438* game);
    // Shows the "start the tournament" prompt if a game has been picked
    void fn_80270C80();
    // Goes to another state
    void fn_80270CD4(int state);
    // Loads the textures and fonts, and makes the widgets
    bool fn_80270FA0();
    bool fn_80271174();
    // Deletes the widgets
    bool fn_8027264C();
    // Makes the list of the games that can be picked
    void fn_802727BC();
    // The game at a place in the list (0 if there's none)
    Struct_80397438* fn_8027290C(int i);
    // How many games can be picked
    int fn_gameCount() const { return unkEC.unk4; }
    // Sets a sprite up
    void fn_8027294C(Struct_801F4F98* w, const char* texture, float x, float y, float* uv,
                     float width, float height, int justify, bool layout, int addressMode);
    // Plays a sound event of the level
    void fn_80272A4C(const char* name, float time, bool restore, bool x);
    // Shows the carousel
    void fn_80272A78();
    // Moves a thumbnail to the middle
    void fn_80272B74(int i);
    // How long the pictures take to slide
    float fn_slideTime();
    // Lays the carousel out after it has turned, moving a thumbnail from one end to the other
    void fn_80272C58(float dt);
    void fn_setNext(Struct_8027264C* item, int neighbour);
    // Makes a thumbnail's widgets
    void fn_802735F8(Struct_8027264C* item, int index, const char* texture, float x);
    // Makes the clapper boards, shows them and makes one
    bool fn_80273C14();
    void fn_80273D30(bool show);
    bool fn_80273DB0(Struct_802765B4* clapper, int index, float x, float y);
    // Starts the tournament
    void fn_80274128();
    // Turns the carousel back and on
    void fn_802743A8(float dt);
    void fn_8027448C(float dt);
    // Makes a game's title and adds it to the title spinner
    void fn_8027459C(int index, int game, const char* text);
    // Runs the timed states (true if one is running)
    bool fn_8027481C(float dt);
    // Moves the level's camera to the talent scout and back
    bool fn_80275844();
    bool fn_802758E8();
    // Plays the talent scout's orb animations
    void fn_80275950();
    void fn_80275998();
    // Slides the magnified pictures
    bool fn_802759E0(int from, int to, int direction);
    // Locks the other players' pads out, or lets them back in
    void fn_80276168(bool lock);
    bool fn_80276324();

    // The state, and what's to happen next
    int fn_state() const { return unk12F; }
    int fn_next() const { return unk12E; }

    /* 0x028 */ Struct_8026FD28_Menu unk28;
    /* 0x0E4 */ Struct_801F65A4* unkE4;   // the HUD
    /* 0x0E8 */ Struct_8009A2A8 unkE8;
    /* 0x0EC */ Struct_80009A94<int> unkEC;  // the games that can be picked
    /* 0x0FC */ Struct_80026CAC unkFC;    // the level's camera
    /* 0x100 */ Struct_80023FF8* unk100;  // what it was looking through
    /* 0x104 */ int unk104;               // the pads' lock to put back (-1 if none)
    /* 0x108 */ int unk108;               // how many turns the random pick makes
    /* 0x10C */ int unk10C;               // and how many it has made
    /* 0x110 */ int unk110;               // the pad choosing (-1 if any)
    /* 0x114 */ float unk114;             // the state timers
    /* 0x118 */ float unk118;
    /* 0x11C */ float unk11C;
    /* 0x120 */ float unk120;             // how long the random spin lasts
    /* 0x124 */ bool unk124;
    /* 0x125 */ bool unk125;              // paused
    /* 0x126 */ bool unk126;              // shown
    /* 0x127 */ bool unk127;              // started
    /* 0x128 */ bool unk128;              // takes input
    /* 0x129 */ bool unk129;              // the random spin's direction
    /* 0x12A */ bool unk12A;              // the camera has moved
    /* 0x12B */ bool unk12B;              // enough players for the game in the middle
    /* 0x12C */ bool unk12C;              // the other pads are locked out
    /* 0x12D */ unsigned char unk12D;     // the heading's style to put back
    /* 0x12E */ char unk12E;              // what's to happen next
    /* 0x12F */ char unk12F;              // the state
};

#endif
