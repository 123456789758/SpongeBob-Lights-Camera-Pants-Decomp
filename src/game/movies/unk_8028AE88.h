#ifndef GAME_UNK_8028AE88_H
#define GAME_UNK_8028AE88_H

// The opening movies (unk_8028AE88.cpp): the screen that plays the movies the game starts with and
// loads the fonts. Placeholder names throughout.

#include "engine/unk_types.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/util/unk_8009A140.h"
#include "game/system/unk_800C5BDC.h"
#include "game/movies/unk_800B18E0.h"

// The opening movies' screen: plays each movie in turn
class Struct_8028AE88 : public Struct_800C8D3C {
public:
    Struct_8028AE88();
    virtual ~Struct_8028AE88();
    // Makes its movie player, starts the movies, steps them on and stops
    virtual void fn_8002A754();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt18();
    // 0x8028B900
    virtual int fn_vt20() { return 4; }
    // Lists the movies
    void fn_addMovies();
    // Starts movie i (if there is one)
    void fn_play(unsigned int i) {
        if (i < unk18.unk4) {
            unk38 = i;
            unk10->fn_800B1A84(Struct_8009A2A8(unk18.unk0[i]).unk0, false, 0);
        }
    }
    // Changes what it's doing (1 and 2 next movie, 3 and 4 playing)
    virtual bool fn_vt24(int state);

    /* 0x10 */ Struct_800B18E0* unk10;
    /* 0x14 */ int unk14;                  // what it's doing
    /* 0x18 */ Struct_8004C728 unk18;      // the movies
    /* 0x28 */ Struct_80009A94<bool> unk28;  // whether each can be skipped
    /* 0x38 */ unsigned int unk38;         // the one playing
    /* 0x3C */ unsigned int unk3C;         // the next one
};

#endif
