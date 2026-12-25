#ifndef GAME_UNK_802B5620_H
#define GAME_UNK_802B5620_H

#include "engine/files/unk_80063AFC.h"
#include "engine/sound/unk_8004C728.h"
#include "game/system/unk_800B04CC.h"
#include "gmThread.h"
#include "gmMachine.h"

// The trailer module (unk_802B5620.cpp). The names are made up.

// The module that plays the trailers
class Struct_802B5620 : public Struct_800B18E0, public Struct_8006C9A0 {
public:
    Struct_802B5620();
    virtual ~Struct_802B5620();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt18();

    // Lists the trailers' files
    void fn_addTrailers();
    // Ends the trailer that's playing
    void fn_802B5B44();
    // Asks the screen to close
    void fn_802B5BB0();
    // Turns the screen's sound down (or back up)
    void fn_802B5BEC(bool on);
    // Plays trailer i
    inline bool fn_play(unsigned int i);

    /* 0x28 */ int unk28;  // whether a trailer's playing
    /* 0x2C */ Struct_8004C728 unk2C;  // the trailers' files
};

int fn_802B5C30(gmThread* a_thread);
int fn_802B5E30(gmThread* a_thread);

extern gmFunctionEntry lbl_803A2060[];

#endif
