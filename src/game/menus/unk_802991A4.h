#ifndef GAME_UNK_802991A4_H
#define GAME_UNK_802991A4_H

// The memory card menu (unk_802991A4.cpp): the system that shows the memory card's messages, which come
// as an XML document naming text widgets to make on the screen, with a menu tree to move between the
// answers. Placeholder names throughout.

#include "game/ui/unk_801F65A4.h"
#include "engine/files/unk_8009EB0C.h"

class Struct_80262F40;

// The menu
class Struct_802991A4 : public Struct_8002A6E8, public Struct_8006C9A0 {
public:
    Struct_802991A4();
    virtual ~Struct_802991A4();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual void fn_vt1C(bool show);

    // Makes the message's screen from the document
    void fn_802998EC(Struct_8009F1C0* doc);
    // Makes the widgets listed in the document's Output element
    bool fn_80299AA4(Struct_8009F0C0* output);
    int fn_state() const { return unkC0; }

    /* 0x28 */ Struct_80009A94<Struct_801E8300*> unk28;  // the answers' widgets
    /* 0x38 */ Struct_80262F40* unk38;                   // the menu tree
    /* 0x3C */ Struct_8009F1C0 unk3C;                    // the message
    /* 0xB4 */ Struct_8009A2A8 unkB4;                    // the screen to go back to
    /* 0xB8 */ bool unkB8;                               // whether input is ignored
    /* 0xB9 */ bool unkB9;                               // whether it's shown
    /* 0xBA */ bool unkBA;                               // whether it's shown over the HUD's screen
    /* 0xBB */ unsigned char unkBB;                      // the heading's style before
    /* 0xBC */ float unkBC;                              // the screen's layout gap before
    /* 0xC0 */ unsigned char unkC0;                      // the state
    /* 0xC1 */ unsigned char unkC1;                      // the memory card's answer
};

// Keeps the HUD the menu is shown on, and the name of its screen
void fn_80299770(Struct_801E47AC* gui);
void fn_80299888(Struct_801E1A2C* screen);

#endif
