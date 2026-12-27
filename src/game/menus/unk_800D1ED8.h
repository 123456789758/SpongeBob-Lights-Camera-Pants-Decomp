#ifndef GAME_UNK_800D1ED8_H
#define GAME_UNK_800D1ED8_H

#include "game/system/unk_800D1A88.h"

// The memory card's menu (unk_800D1ED8.cpp). Placeholder names throughout.

class Struct_8009F0C0;

// One of the memory card's save slots: how big it is, and its name (the size is read from the
// next one's first int)
struct Struct_800D35A0_Slot {
    /* 0x00 */ int unk0;
    /* 0x04 */ char unk4[0x80];
};

// The memory card's menu: new game, save game, load game and the boot scan, and the pages they go
// through
class Struct_800D35A0 : public Struct_800D1BE8 {
public:
    Struct_800D35A0();
    virtual ~Struct_800D35A0();
    virtual void fn_vt0C();
    virtual int fn_vt10(Struct_8009F0C0** e);
    virtual int fn_vt14(const char* command);
    virtual bool fn_vt18();
    virtual bool fn_vt1C();
    virtual bool fn_vt20();
    virtual bool fn_vt24();

    // Leaves the menu, goes to the menu's first state, and takes the card's code to a state
    int fn_800D3240();
    void fn_800D3264();
    void fn_800D34BC(int code);
    // Makes the page (what's active and how it can be used), puts a message on it, a message or text
    // in a numbered widget
    void fn_800D3288(const char* interactType, int active);
    void fn_800D3310(int message);
    void fn_800D3348(const char* id);
    void fn_800D33E0(int widget, int message);
    void fn_800D342C(int widget, const char* text);

    // The save file (all the slots), and the slots in it
    /* 0x30 */ char* unk30;
    /* 0x34 */ Struct_800D35A0_Slot* unk34;
    // The page's element
    /* 0x38 */ Struct_8009F0C0* unk38;
    // What it's doing (1 boot scan, 2 new game, 3 load game, 4 save game), its state, the state before
    // and the one to go back to, how far it is with the card and the chosen option
    /* 0x3C */ int unk3C;
    /* 0x40 */ int unk40;
    /* 0x44 */ int unk44;
    /* 0x48 */ int unk48;
    /* 0x4C */ int unk4C;
    /* 0x50 */ int unk50;
    // The card slot, the slot saved to, and whether there's a card in each slot (and was)
    /* 0x54 */ int unk54;
    /* 0x58 */ int unk58;
    /* 0x5C */ bool unk5C[2];
    /* 0x5E */ bool unk5E[2];
};

// Makes the memory card's menu
Struct_800D35A0* fn_800D35A0();

#endif
