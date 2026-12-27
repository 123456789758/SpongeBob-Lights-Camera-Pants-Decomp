#ifndef GAME_UNK_80293A48_H
#define GAME_UNK_80293A48_H

// The character select screen (unk_80293A48.cpp): four players pick a character and, for the
// computer's ones, a skill, then the screen goes on to the level select. The names are made up.

#include "game/ui/unk_801F65A4.h"
#include "engine/util/unk_8009A140.h"

class Struct_801F377C;
class Struct_801F4F98;
class Struct_80262414;
class Struct_80262F40;
class Struct_800477D4;

// One of the four places on the screen
struct Struct_802988EC {
    // The character portraits
    Struct_80009A94<Struct_801F4F98*>& fn_portraits() { return unk44; }

    // 0x802988EC
    Struct_802988EC() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
        unkC = 0;
        unk10 = 0;
        unk14 = 0;
        unk18 = 0;
        unk1C = 0;
        unk24 = -1;
        unk28 = -1;
        unk2C.fn_clear();
        unk3C = 1;
        unk40 = false;
        unk20 = Struct_8009A2A8::fn_empty();
        unk41 = 0;
    }

    // Its frame, its number and its character spinner, the thought bubble and the computer's one
    /* 0x00 */ Struct_801F4F98* unk0;
    /* 0x04 */ Struct_801F4F98* unk4;
    /* 0x08 */ Struct_80262414* unk8;
    /* 0x0C */ Struct_801F4F98* unkC;
    /* 0x10 */ Struct_801F4F98* unk10;
    // The computer's skill menu
    /* 0x14 */ Struct_80262F40* unk14;
    /* 0x18 */ int unk18;
    // The prompt under it
    /* 0x1C */ Struct_801F377C* unk1C;
    // The chosen character's name
    /* 0x20 */ Struct_8009A2A8 unk20;
    // The pad that's picked it, and the player choosing for it
    /* 0x24 */ int unk24;
    /* 0x28 */ int unk28;
    // The computer's places this player chooses for
    /* 0x2C */ Struct_80009A94<int> unk2C;
    // The computer's skill (0-2), and whether it's changed
    /* 0x3C */ int unk3C;
    /* 0x40 */ bool unk40;
    // What it's doing (0 not joined, 1 character, 2 skill prompt, 3 done, 4 waiting for a
    // chooser, 5 character for another, 6 skill prompt for another, 7 done for another)
    /* 0x41 */ unsigned char unk41;
    // The character portraits, and the skill texts
    /* 0x44 */ Struct_80009A94<Struct_801F4F98*> unk44;
    /* 0x54 */ Struct_80009A94<Struct_801E8300*> unk54;
};

// What each pad did this frame, with the stick's repeat
struct Struct_80298364 {
    Struct_80298364() {
        for (int i = 0; i < 4; i++) {
            unk0[i] = 0;
            unk24[i] = 0;
            unk10[i] = 0.0f;
        }
        unk20 = 0x40000;
    }

    // Reads pad i
    bool fn_80298364(float dt, int i);

    // What happened: 1 up, 2 down, 4 left, 8 right, 0x2000 confirm, 0x8000 start, 0x10000 cancel
    /* 0x00 */ unsigned int unk0[4];
    // How long the stick has been held
    /* 0x10 */ float unk10[4];
    // The pad mask
    /* 0x20 */ unsigned int unk20;
    // Where the stick is held (0 centre, 1 down, 2 up, 3 left, 4 right)
    /* 0x24 */ unsigned char unk24[4];
};

// The screen
class Struct_80293A48 : public Struct_8002A6E8, public Struct_8006C9A0 {
public:
    Struct_80293A48();
    virtual ~Struct_80293A48();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual void fn_vt1C(bool show);
    virtual void fn_vt20(bool enter);

    // Cancels back to before anyone joined
    void fn_80294E6C();
    // Pops the computer's thought bubble of place i up
    void fn_showThought(int i, const char* character);
    // Makes the widgets of place i
    bool fn_80294F2C(int i);
    bool fn_8029521C(int i);
    bool fn_802953C8(int i);
    bool fn_80295944(int i);
    bool fn_8029675C(int i);
    // Shows the computer's skill as picked, and the three to pick from
    void fn_802960BC(int i);
    void fn_80296474(int i, bool cpu);
    // Shows or hides the skill texts
    void fn_80296988(int i, bool show);
    // Changes what place i is doing
    void fn_80296A0C(int i, int state);
    // Sets the places nobody has joined waiting for a chooser
    void fn_802970BC();
    void fn_80297128();
    // Picks whose turn it is to choose for the computer
    void fn_80297194();
    // Reads the places from the profile, and writes them back
    void fn_80297388();
    void fn_802974F0();
    // Writes them back and goes on to the level select
    void fn_802976DC();
    // Sets up an image widget
    void fn_8029791C(Struct_801F4F98* w, const char* texture, const float* uv, int a, bool b, int c,
                     float x, float y, float width, float height);
    // A character's portrait's texture, from its name
    void fn_80297A1C(const char* name, char* out, bool out_);
    // A character's prompt text, and a character's name
    void fn_80297BB4(const char* name, char* out);
    void fn_80297D50(int character, char* out);
    // A character's portrait's texture (the one going out if out_)
    void fn_80297E30(int character, char* out, bool out_);
    // The next (or previous) character nobody else has
    int fn_80297FD8(int i, bool back);
    // Starts and stops the bubble sound
    void fn_80298248();
    void fn_802982D4();
    // Plays a sound
    void fn_80298338(const char* name, bool a, bool b, float time);
    // Leaves the screen
    void fn_80298880();

    // Has the first player who's joined choose for the computer
    void fn_pickChooser();
    int fn_getChooser() const { return unk204; }  // who chooses for the computer

    int fn_phase() const { return unk210; }

    /* 0x28 */ Struct_802988EC unk28[4];
    /* 0x1B8 */ int unk1B8;
    // How many have joined, and how many are done
    /* 0x1BC */ int unk1BC;
    /* 0x1C0 */ int unk1C0;
    // Whether everyone who joined is done
    /* 0x1C4 */ bool unk1C4;
    /* 0x1C8 */ Struct_800477D4* unk1C8;
    /* 0x1CC */ Struct_801E1A2C* unk1CC;
    /* 0x1D0 */ Struct_801F65A4* unk1D0;
    // The heading text before
    /* 0x1D4 */ Struct_8009A2A8 unk1D4;
    /* 0x1D8 */ Struct_80298364 unk1D8;
    // How many human players there are, and who chooses for the computer
    /* 0x200 */ int unk200;
    /* 0x204 */ int unk204;
    /* 0x208 */ bool unk208;
    /* 0x209 */ bool unk209;
    /* 0x20A */ bool unk20A;
    // Whether it's entered, and loaded
    /* 0x20B */ bool unk20B;
    /* 0x20C */ bool unk20C;
    // Whether the places are to be set from the profile
    /* 0x20D */ bool unk20D;
    /* 0x20E */ bool unk20E;
    // The heading's style before
    /* 0x20F */ unsigned char unk20F;
    /* 0x210 */ unsigned char unk210;
    /* 0x211 */ bool unk211;
    /* 0x214 */ int unk214;
};

// Gives the screen the HUD it's shown on
void fn_80294A74(Struct_80293A48* select, Struct_801F65A4* hud);
// The callbacks of the skill menu
void fn_80294E1C(void* data);
void fn_80294E38(void* data);
void fn_80294E50(void* data);

#endif
