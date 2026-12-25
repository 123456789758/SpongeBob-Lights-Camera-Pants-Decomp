#ifndef GAME_UNK_8017B4CC_H
#define GAME_UNK_8017B4CC_H

#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/jellyfishfields/thetidepiper/unk_800DC068.h"

// Jellyfish Jamboree: The jellyfish, object type 0x54 (unk_8017B4CC.cpp). Its part is made by its
// own unit. Placeholder names throughout.

class Struct_8017F308;

// The mini-game's jellyfish: it comes in three sizes
class Struct_8017B4CC : public Struct_800DC068 {
public:
    Struct_8017B4CC(const Struct_80026CAC& h);
    virtual ~Struct_8017B4CC();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    virtual unsigned int fn_vt44();

    // Scales its model to a size
    void fn_8017B74C(float scale);

    /* 0x80 */ int unk80;    // its size (0 small, 1 medium, 2 large)
    /* 0x84 */ float unk84;  // the scale it's drawn at
};

// Gives a jellyfish object its size (0 small, 1 medium, 2 large), and scales it
void fn_8017B688(Struct_80021F3C* o, int size);
void fn_8017B8C8(Struct_80021F3C* o, const Struct_80007C74* scale);

// The jellyfish object's part
Struct_8017F308* fn_8017BA3C(Struct_80021F3C* o);

#endif
