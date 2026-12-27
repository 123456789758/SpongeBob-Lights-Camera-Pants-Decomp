#ifndef GAME_UNK_802578C4_H
#define GAME_UNK_802578C4_H

// Jig on the Brig: The dancer's part (unk_802578C4.cpp). The names are made up.

#include "game/minigames/sandstadium/jigonthebrig/unk_80253B00.h"

// What the dancer's part is made from
struct Struct_80257968_Data : public Struct_800BEBE8_Data {
    /* 0xC4 */ const char* unkC4;  // the manager's object
    /* 0xC8 */ int unkC8;          // the dancer's place
};

// One button of a set: how the dancer did, and what's to press
struct Struct_80258F38 {
    /* 0x00 */ int unk0;   // the result
    /* 0x04 */ bool unk4;  // it can be pressed now
    /* 0x08 */ int unk8;   // the button
    /* 0x0C */ int unkC;   // its icon
};

// The buttons of the set a dancer is pressing
struct Struct_80258B30 {
    // The i'th button
    Struct_80258F38& fn_button(unsigned int i) { return unkC.unk0[i]; }

    /* 0x00 */ int unk0;  // the set's result
    /* 0x04 */ int unk4;  // the button being pressed
    /* 0x08 */ int unk8;  // the next result
    /* 0x0C */ Struct_80009A94<Struct_80258F38> unkC;
};

// A dancer: pressing the buttons as they come, dancing the move shown and keeping the score
class Struct_802578C4 : public Struct_800BE874 {
public:
    Struct_802578C4() {
        unk3D4 = 0;
        unk3A8 = 0;
        unk3E4 = -1;
        unk3E9 = false;
        unk3EC = 0;
        unk3B4.unk0 = 0;
        unk3B4.unk4 = 0;
        unk3E8 = false;
    }
    virtual ~Struct_802578C4();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();
    // 0x8025A144
    // The dancer's animations
    virtual Struct_8001C9D4* fn_vt54(int* count) {
        *count = 15;
        return unk3F0;
    }
    virtual void fn_vt58();
    virtual void fn_vt5C(Struct_8001C9D4* s, const char* event);

    // Its i'th animation
    Struct_8001C9D4& fn_anim(int i) { return unk3F0[i]; }
    // Sets its state (and its mover's)
    void fn_80257BF0(int state);
    // The states: waiting, idle, pressing the buttons and dancing
    void fn_80257D60();
    void fn_80257DA8();
    void fn_80257DF0();
    void fn_8025815C(float dt);
    // The button pressed this frame (-1 if none)
    int fn_80257EE8();
    // Dances move, turning to face as its animation says
    void fn_802587EC(int move);
    // Records the next button's result
    void fn_80258B30(int result);
    // Starts a set of buttons
    void fn_80258C70();
    // Lets the current button be pressed, ends its time, and presses it for a computer player
    void fn_80258E28(int button);
    void fn_80258E64();
    void fn_80258ED0(int button);
    // Adds a button to the set
    void fn_80258F38(int icon);
    // Adds points
    void fn_80258FBC(int points, bool notify);

    /* 0x39C */ int unk39C;       // state
    /* 0x3A0 */ float unk3A0;     // the turn's time
    /* 0x3A4 */ int unk3A4;       // the turn's step
    /* 0x3A8 */ int unk3A8;       // the move
    /* 0x3AC */ int unk3AC;       // the kind of turn
    /* 0x3B0 */ float unk3B0;     // the angle turned
    /* 0x3B4 */ Struct_80258B30 unk3B4;
    /* 0x3D0 */ int unk3D0;       // how a computer player does
    /* 0x3D4 */ int unk3D4;       // the score
    /* 0x3D8 */ const char* unk3D8;
    /* 0x3DC */ Struct_80026CAC unk3DC;  // the manager
    /* 0x3E0 */ int unk3E0;              // the place
    /* 0x3E4 */ int unk3E4;              // the last move
    /* 0x3E8 */ bool unk3E8;             // the stick is held
    /* 0x3E9 */ bool unk3E9;
    /* 0x3EC */ int unk3EC;
    /* 0x3F0 */ Struct_8001C9D4 unk3F0[15];
};

// Registers the dancer's script functions
void fn_80259588(gmMachine* a_machine);

// Makes a dancer's part from its data
Struct_802578C4* fn_80257968(Struct_80021F3C* o, Struct_80022270* data);

#endif
