#ifndef GAME_UNK_80262F40_H
#define GAME_UNK_80262F40_H

// The menu tree widget (unk_80262F40.cpp): named states, each with up to four branches and the
// functions to call on entering, leaving and confirming it. The names are made up.

#include "game/ui/widgets/unk_801EB138.h"

// A function to call with an argument
struct Struct_8026350C {
    // NON-MATCHING: first draft
    Struct_8026350C() : unk0(0), unk4(0) {}
    // NON-MATCHING: first draft
    Struct_8026350C(void (*fn)(void*), void* arg) : unk0(fn), unk4(arg) {}
    void fn_call() const {
        // NON-MATCHING: first draft
        if (unk0 != 0) {
            unk0(unk4);
        }
    }

    /* 0x00 */ void (*unk0)(void*);
    /* 0x04 */ void* unk4;
};

// The menus' highlight and unhighlight callbacks are Struct_801E8300::fn_8026377C and fn_80263808
// (unk_80262F40.cpp), which a Struct_8026350C calls with the widget as its argument. A member
// function can't be had as a plain function pointer, so they're declared by their names in the target.
extern "C" void fn_8026377C__15Struct_801E8300Fv(void* widget);
extern "C" void fn_80263808__15Struct_801E8300Fv(void* widget);

// A state of the tree
struct Struct_80263620 {
    // NON-MATCHING: first draft
    Struct_80263620(int index) : unk1C(index) {
        for (int i = 0; i < 4; i++) {
            unk20[i] = 0;
        }
    }

    /* 0x00 */ Struct_8009A2A8 unk0;  // its name
    /* 0x04 */ Struct_8026350C unk4;  // called on entering it
    /* 0x0C */ Struct_8026350C unkC;  // and on leaving
    /* 0x14 */ Struct_8026350C unk14;  // and on confirming
    /* 0x1C */ int unk1C;  // its index
    /* 0x20 */ Struct_80263620* unk20[4];  // the states it leads to
};

// A widget keeping track of where in a tree of menus the player is
class Struct_80262F40 : public Struct_801E8300 {
public:
    Struct_80262F40(const Struct_8009A2A8& name);
    virtual ~Struct_80262F40();
    virtual bool fn_vt10();
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt1C();
    virtual int fn_vt2C();

    // Finds or makes the state named after a widget, and one with a name
    Struct_80263620* fn_8026309C(Struct_801E8300* w);
    Struct_80263620* fn_802630C0(const Struct_8009A2A8& name);
    // Makes one state a branch of another
    void fn_80263134(Struct_801E8300* w, int branch, Struct_801E8300* child);
    void fn_8026315C(const Struct_8009A2A8& name, int branch, const Struct_8009A2A8& child);
    // Goes to a state
    void fn_8026320C(Struct_801E8300* w);
    void fn_80263230(const Struct_8009A2A8& name);
    // The current state's name
    Struct_8009A2A8 fn_802632B0();
    // Calls every state's leaving function
    void fn_802632EC();
    // Deletes the states
    void fn_8026336C();
    // Takes a branch from the current state
    void fn_80263414(int branch);
    // Confirms the current state
    void fn_802634A8();
    // Sets the functions of a state
    void fn_802634E8(Struct_801E8300* w, const Struct_8026350C& f);
    void fn_8026350C(const Struct_8009A2A8& name, const Struct_8026350C& f);
    void fn_80263550(Struct_801E8300* w, const Struct_8026350C& f);
    void fn_80263574(const Struct_8009A2A8& name, const Struct_8026350C& f);
    void fn_802635B8(Struct_801E8300* w, const Struct_8026350C& f);
    void fn_802635DC(const Struct_8009A2A8& name, const Struct_8026350C& f);
    // Makes a state and finds one
    Struct_80263620* fn_80263620(const Struct_8009A2A8& name);
    Struct_80263620* fn_80263700(const Struct_8009A2A8& name);

    /* 0x74 */ Struct_80263620* unk74;  // the root
    /* 0x78 */ Struct_80263620* unk78;  // the current state
    /* 0x7C */ Struct_80009A94<Struct_80263620*> unk7C;  // every state
};

#endif
