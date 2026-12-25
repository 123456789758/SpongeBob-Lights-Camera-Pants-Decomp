#ifndef GAME_UNK_80179FA4_H
#define GAME_UNK_80179FA4_H

#include "game/rendering/unk_801786C8.h"

// The front end's screen (unk_80179FA4.cpp and the start of unk_8017B4CC.cpp): the screen that runs
// the title, the menus, the level and character select and the trailers, and the levels started
// from them. Placeholder names throughout.

class Struct_800477D4;
class Struct_800D5114;
class Struct_801F65A4;
class Struct_8026FD28;
class Struct_80293A48;
class Struct_80298B14;
class Struct_802B5620;

// The front end's screen
class Struct_80179FA4 : public Struct_8017990C {
public:
    Struct_80179FA4(Struct_801F65A4* hud);
    virtual ~Struct_80179FA4();
    virtual void fn_8002A754();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt18();
    virtual int fn_vt20();
    virtual bool fn_vt2C(int state);

    // Starts the title music, and stops it (fading over fade)
    void fn_8017B3AC(float fade);
    void fn_8017B468(float fade);

    /* 0x28 */ float unk28;  // how long until the music starts again (not counting down if < 0)
    /* 0x2C */ Struct_800D5114* unk2C;
    /* 0x30 */ Struct_801F65A4* unk30;
    /* 0x34 */ Struct_8026FD28* unk34;
    /* 0x38 */ Struct_80293A48* unk38;
    /* 0x3C */ Struct_80298B14* unk3C;
    /* 0x40 */ Struct_802B5620* unk40;
    /* 0x44 */ Struct_800477D4* unk44;  // the music
};

#endif
