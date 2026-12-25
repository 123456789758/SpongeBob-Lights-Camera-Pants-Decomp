#ifndef GAME_UNK_80260A60_H
#define GAME_UNK_80260A60_H

// The overlay screen (unk_80260A60.cpp): the widescreen bars, the heading with its button prompts
// and the controller error message. The names are made up.

#include "game/ui/unk_801E1008.h"

class Struct_801F4F98;
class Struct_801F377C;

// One of the heading's button prompts
struct Struct_802623FC {
    // 0x802623FC
    Struct_802623FC() : unk0(0), unk4(0), unk8(0), unkC(0) {
    }

    /* 0x00 */ int unk0;  // the button (0 for none)
    /* 0x04 */ Struct_801E8300* unk4;  // the icon's and label's parent
    /* 0x08 */ Struct_801F4F98* unk8;  // the icon
    /* 0x0C */ Struct_801F377C* unkC;  // the label
};

// The overlay screen
class Struct_80260A60 : public Struct_801E1A2C {
public:
    Struct_80260A60(const Struct_8009A2A8& name);
    virtual ~Struct_80260A60();
    virtual bool fn_vt18();

    // Puts a button prompt in one of the heading's three places
    void fn_80261430(int place, int button);
    // Sets the prompts up for a style of heading (0 for none)
    void fn_80261D30(int style);
    // Shows or hides the controller error message
    void fn_80262194(bool show, int message);
    // Whether the error message is up
    bool fn_802622A0();
    // Brings the widescreen bars in or takes them out
    void fn_802622BC(bool show, float time);
    // Fades the heading in or out
    void fn_802623AC(bool show, float time);

    // Makes a sprite, adds it to the screen and sets it up
    Struct_801F4F98* fn_addSprite(const Struct_8009A2A8& name);
    // The same for a text widget
    Struct_801F377C* fn_addText(const Struct_8009A2A8& name);

    /* 0x6C */ Struct_801E8300* unk6C;  // the heading's parent
    /* 0x70 */ Struct_801F377C* unk70;  // the heading
    /* 0x74 */ Struct_802623FC unk74[3];  // the button prompts
    /* 0xA4 */ int unkA4;  // the style
    /* 0xA8 */ Struct_801F4F98* unkA8;  // the top widescreen bar
    /* 0xAC */ Struct_801F4F98* unkAC;  // the bottom one
    /* 0xB0 */ Struct_801F377C* unkB0;  // the error message
    /* 0xB4 */ Struct_801F4F98* unkB4;  // the error message's background
    /* 0xB8 */ bool unkB8;  // whether the heading's shown
    /* 0xB9 */ bool unkB9;  // whether the bars are in
};

#endif
