#ifndef GAME_UNK_800D3630_H
#define GAME_UNK_800D3630_H

// The game's screen (unk_800D3630.cpp): the level being played and the menus on top of it.
// Placeholder names throughout.

#include "game/rendering/unk_801786C8.h"

class Struct_801F65A4;
class Struct_801FD934;
class Struct_8025A154;

// The game's screen: the level, its HUD, the effects over it, the pause menu and the tally, and
// which of them are shown in each of its states (0 nothing, 1 menus, 2 loading, 3 playing, 5, 6
// paused, 7 the tally)
class Struct_800D3630 : public Struct_8017990C {
public:
    Struct_800D3630(Struct_801F65A4* hud);
    virtual ~Struct_800D3630();
    virtual void fn_8002A754();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt18();
    virtual int fn_vt20();
    virtual bool fn_vt2C(int state);
    virtual void fn_vt30(Struct_8002A6E8* hud);
    // Steps the screens on
    void fn_800D46E0();

    /* 0x28 */ Struct_8002A6E8* unk28;
    /* 0x2C */ Struct_801F65A4* unk2C;
    /* 0x30 */ Struct_801FD934* unk30;
    /* 0x34 */ Struct_8025A154* unk34;
    /* 0x38 */ bool unk38;
    /* 0x39 */ bool unk39;
};

#endif
