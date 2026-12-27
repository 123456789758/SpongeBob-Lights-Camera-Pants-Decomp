#ifndef GAME_UNK_80298B14_H
#define GAME_UNK_80298B14_H

// The title screen's system (unk_80298B14.cpp): it plays the title movie, waits for a button and now and
// then plays one of a list of movies or a level as a demonstration. Placeholder names throughout.

#include "engine/sound/unk_8004C728.h"
#include "game/movies/unk_800B18E0.h"

// The title screen
class Struct_80298B14 : public Struct_800B18E0 {
public:
    Struct_80298B14();
    virtual ~Struct_80298B14();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual void fn_vt1C(bool fromMenu);
    // Changes the state
    virtual bool fn_vt24(int state);

    // Plays the demonstration movie number i
    void fn_80298FC4(unsigned int i);
    // Stops the movie
    void fn_8029902C();
    // Stops the movie and leaves the title screen
    void fn_80299084();
    // Starts the title music, or stops it
    void fn_802990E8(bool play);

    /* 0x18 */ float unk18;  // how long the title has been up
    /* 0x1C */ int unk1C;    // the state: 1 starting, 2 waiting, 3 choosing a demonstration, 4 showing it
    /* 0x20 */ Struct_8004C728 unk20;  // the demonstration movies
};

#endif
