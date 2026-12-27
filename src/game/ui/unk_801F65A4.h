#ifndef GAME_UNK_801F65A4_H
#define GAME_UNK_801F65A4_H

#include "game/rendering/unk_800AAD20.h"
#include "game/ui/unk_801E47AC.h"
#include "engine/rendering/unk_80062F18.h"

// The HUD (unk_801F65A4.cpp): a screen manager of its own, drawn over the game with its own camera
// and lights. The names are made up.

struct RpLight;
class Struct_80260A60;

// The HUD
class Struct_801F65A4 : public Struct_801E47AC {
public:
    // Its overlay
    Struct_80260A60* fn_overlay() const { return unkE0; }

    Struct_801F65A4();
    virtual ~Struct_801F65A4();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual bool fn_vt50();
    // Shows the screen with that name (or keeps the name for the loading screen to show)
    virtual bool fn_vt70(const Struct_8009A2A8& name);
    virtual float fn_vt8C();
    virtual bool fn_vt90();
    // Shows the screen with that name, through the loading screen or not
    virtual bool fn_vt98(const Struct_8009A2A8& name, bool direct);

    // Draws a screen with the HUD's camera
    void fn_801F69D8(Struct_801E1A2C* screen, RwMatrixTag* m);
    // Makes and frees the camera
    bool fn_801F7164();
    void fn_801F7330();
    // Sets the part of the view in use, and gets it and the view's size
    void fn_801F73C0(float width, float height);
    void fn_801F74E0(float* x, float* y, float* width, float* height);
    void fn_801F7504(float* width, float* height);
    // Makes the demo's message
    void fn_801F774C();

    /* 0xC0 */ float unkC0;  // the screen's size
    /* 0xC4 */ float unkC4;
    /* 0xC8 */ float unkC8;  // the part in use: where it is
    /* 0xCC */ float unkCC;
    /* 0xD0 */ float unkD0;  // and its size
    /* 0xD4 */ float unkD4;
    /* 0xD8 */ bool unkD8;  // whether it's set up
    /* 0xDC */ RwCamera* unkDC;
    /* 0xE0 */ Struct_80260A60* unkE0;  // the overlay
    /* 0xE4 */ Struct_801E1A2C* unkE4;  // the demo's message
    /* 0xE8 */ float unkE8;             // its flashing time
    /* 0xEC */ Struct_801E1A2C* unkEC;
    /* 0xF0 */ Struct_801E1A2C* unkF0;  // the splits' layout
    /* 0xF4 */ Struct_800AAD20 unkF4;  // the lights lighting it
    /* 0xF8 */ RpLight* unkF8;
    /* 0xFC */ RpLight* unkFC;
    /* 0x100 */ RpLight* unk100;
    /* 0x104 */ unsigned char unk104;  // the lights' slots
    /* 0x105 */ unsigned char unk105;
    /* 0x106 */ unsigned char unk106;
};

// The one the screen being made is to use (0 to have it make its own)
extern Struct_801F65A4* lbl_804E6A7C;
// The HUD (0 if there isn't one)
Struct_801F65A4* fn_801F66E8();
// Pulls a point of the view in towards its middle if it's outside the margin
void fn_801F7518(float margin, float* x, float* y);

#endif
