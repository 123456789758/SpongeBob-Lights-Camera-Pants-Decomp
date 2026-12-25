#ifndef GAME_UNK_800DA9D0_H
#define GAME_UNK_800DA9D0_H

#include "engine/world/unk_8006E550.h"
#include "engine/objects/unk_80021BB0.h"

// A room that waits for the loading screen (unk_800DA9D0.cpp). Placeholder names throughout.

class gmThread;
class gmMachine;

// A room that doesn't start until the world says it can: its start is put off until then
class Struct_800DA9D0 : public Struct_8006E550 {
public:
    Struct_800DA9D0(Struct_8005DF84* world, Struct_8006E550_Data* data);
    virtual ~Struct_800DA9D0();
    // Whether it can be played in: not while the loading screen's still up
    virtual bool fn_vt38();
    // Starts it (when the world lets it)
    virtual void fn_vt40();

    // Starts it now if it was put off
    void fn_800DAB38();

    // Whether its start was put off
    /* 0x9C */ bool unk9C;
};

#endif
