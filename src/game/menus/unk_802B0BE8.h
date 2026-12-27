#ifndef GAME_UNK_802B0BE8_H
#define GAME_UNK_802B0BE8_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/files/unk_80063AFC.h"

// The progress map: the part of its object, its data and its scripts' functions
// (unk_802B0BE8.cpp). The names are made up.

struct Struct_80024768;
class gmMachine;
class Struct_801E1A2C;
class Struct_801F4F98;
class Struct_801E8300;

// A location on the progress map: its names and, once set up, its object and widgets
struct Struct_802B0C74_Location {
    Struct_802B0C74_Location();

    /* 0x00 */ const char* unk0;  // its object's name
    /* 0x04 */ const char* unk4;  // its icon's texture
    /* 0x08 */ Struct_80026CAC unk8;       // its object
    /* 0x0C */ RwV3d unkC;                 // where it is
    /* 0x18 */ Struct_801F4F98* unk18;     // its icon
    /* 0x1C */ Struct_801F4F98* unk1C;     // the background behind it once won
    /* 0x20 */ Struct_801F4F98* unk20;     // and the winner
};

struct Struct_802B0C74_Names {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ const char* unk4;
};

struct Struct_802B0C74_Times {
    /* 0x00 */ float unk0;  // moving between locations
    /* 0x04 */ float unk4;  // at a new location
    /* 0x08 */ float unk8;  // before the clapperboard closes
    /* 0x0C */ float unkC;  // between the scores
};

// The data the progress map is made from
struct Struct_802B0C74_Data : public Struct_80022270 {
    /* 0x60 */ Struct_80024768* unk60;       // its script
    /* 0x64 */ const char* unk64;  // the camera to use
    /* 0x68 */ Struct_802B0C74_Times unk68;
    /* 0x78 */ Struct_802B0C74_Names unk78[9];
    /* 0xC0 */ const char* unkC0;     // the background's texture
    /* 0xC4 */ const char* unkC4[6];  // the winners' icons' textures
    /* 0xDC */ const char* unkDC;     // the clapperboard's textures
    /* 0xE0 */ const char* unkE0;
    /* 0xE4 */ int unkE4;  // the progress and winner to show (instead of the save's)
    /* 0xE8 */ int unkE8;
};

// The progress map: flies the camera along the locations to the player's progress, shows the
// location's clapperboard, and then the leaders
class Struct_802B0C74 : public Struct_8002CE84, public Struct_8006C9A0 {
public:
    Struct_802B0C74() : Struct_8002CE84(0, 4, 0) {
        unk3C = 0.0f;
        fn_clearWidgets();
    }
    virtual ~Struct_802B0C74();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    // The object it's a part of
    Struct_80021F3C* fn_owner() const { return Struct_80023F8C::unk4; }

    // Forgets the widgets
    void fn_clearWidgets() {
        unk1CC = 0;
        unk1D0 = 0;
        unk1D4 = 0;
        unk1D8 = 0;
        unk1DC = 0;
        unk1E0 = 0;
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 3; j++) {
                unk1E4[i][j] = 0;
            }
        }
    }

    // Builds location i's widgets on its screen
    void fn_802B11AC(int i, Struct_801E1A2C* screen);
    // Builds the scoreboard
    void fn_802B1EF0(Struct_801E1A2C* screen);
    // Moves on to a state
    void fn_802B2830(int state);
    // The states' steps
    void fn_802B29E4(float dt);
    void fn_802B2DDC(float dt);
    void fn_802B2FB4(float dt);
    void fn_802B30A8(float dt);
    void fn_802B3430(float dt);
    void fn_802B3510(float dt);
    void fn_802B36B0(float dt);
    // Ends it
    void fn_802B36F0();
    // Shows or hides the i'th leader's score
    void fn_802B3814(int i, bool visible);
    // Starts over at the first location
    void fn_802B38C0();
    // Builds every location's widgets again
    void fn_802B3C78();
    // Plays a sound
    void fn_802B3D78(const char* name);

    /* 0x38 */ int unk38;    // the state
    /* 0x3C */ float unk3C;  // how long it's been in it
    /* 0x40 */ int unk40;    // the step in it
    /* 0x44 */ int unk44;    // the location the camera's at
    /* 0x48 */ int unk48;    // and the one it's going to
    /* 0x4C */ Struct_802B0C74_Times unk4C;
    /* 0x5C */ const char* unk5C;
    /* 0x60 */ Struct_80026CAC unk60;  // the camera
    /* 0x64 */ Struct_802B0C74_Location unk64[9];
    /* 0x1A8 */ const char* unk1A8;
    /* 0x1AC */ const char* unk1AC[6];
    /* 0x1C4 */ const char* unk1C4;
    /* 0x1C8 */ const char* unk1C8;
    /* 0x1CC */ Struct_801E8300* unk1CC;  // the clapperboard and its top
    /* 0x1D0 */ Struct_801E8300* unk1D0;
    /* 0x1D4 */ Struct_801E8300* unk1D4;  // its texts
    /* 0x1D8 */ Struct_801E8300* unk1D8;
    /* 0x1DC */ Struct_801E8300* unk1DC;
    /* 0x1E0 */ Struct_801E8300* unk1E0;
    /* 0x1E4 */ Struct_801E8300* unk1E4[4][3];  // the leaders' scores
    /* 0x214 */ int unk214;
    /* 0x218 */ int unk218;
};

// Makes a progress map for o from data
Struct_802B0C74* fn_802B0C74(Struct_80021F3C* o, Struct_802B0C74_Data* data);
// Registers the scripts' functions
void fn_802B3F74(gmMachine* a_machine);

#endif
