#ifndef GAME_UNK_802A6B50_H
#define GAME_UNK_802A6B50_H

#include "engine/objects/unk_80021BB0.h"

struct Struct_80022270;
class gmThread;
class gmMachine;

// The credits screen's mode part (unk_802A6B50.cpp and unk_802A6E24.cpp). Names are made up.

class Struct_802A6B50 : public Struct_8002CE84 {
public:
    Struct_802A6B50();
    virtual ~Struct_802A6B50();
    // Releases it
    virtual void fn_vt0C();
    // Switches it on
    virtual bool fn_vt14();
    // Leaves the credits when a button is pressed
    virtual void fn_vt2C(float dt);
};

// Makes the credits' mode part for o and registers its script functions
Struct_802A6B50* fn_802A6BB8(Struct_80021F3C* o, Struct_80022270* data);
// The script function that leaves the credits, and its registration
int fn_802A6D38(gmThread* a_thread);
void fn_802A6DE0(gmMachine* m);

#endif
