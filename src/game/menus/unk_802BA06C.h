#ifndef GAME_UNK_802BA06C_H
#define GAME_UNK_802BA06C_H

#include "game/menus/unk_802B4950.h"
#include "game/movies/unk_802B5620.h"
#include "engine/sound/unk_80047788.h"
#include "engine/sound/unk_8004C728.h"

// The title movie screen (unk_802BA06C.cpp; its last virtuals are at the start of
// unk_802BA79C.cpp). The names are made up.

// The title movie screen: plays the title movie over the common sounds and music, and starts a
// level's demo if nobody presses a button
class Struct_802BA06C : public Struct_800C8D3C {
public:
    Struct_802BA06C();
    virtual ~Struct_802BA06C();
    virtual void fn_8002A754();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt18();
    virtual int fn_vt20();
    // Changes the state (2 waiting to play, 4 playing)
    virtual bool fn_vt24(int state);

    // Lists the movies
    void fn_addMovies();
    // Plays movie i (false if there's none or it can't)
    inline bool fn_play(unsigned int i);
    // Stops the music
    inline void fn_stopSound();
    // Stops the music and the movie
    void fn_802BA39C();

    /* 0x10 */ Struct_800B18E0* unk10;  // the movie
    /* 0x14 */ int unk14;  // the state
    /* 0x18 */ Struct_8004C728 unk18;  // the movies' files
    /* 0x28 */ int unk28;  // the movie playing
    /* 0x2C */ unsigned int unk2C;  // the movie to play next
    /* 0x30 */ Struct_800477D4* unk30;  // the music
    /* 0x34 */ Struct_800489D8* unk34;
};

extern int lbl_804E6320;
extern int lbl_804E6324;

#endif
