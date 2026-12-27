#ifndef GAME_UNK_802938FC_H
#define GAME_UNK_802938FC_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Loot Scootin': The Dutchman's object (type 0x84, unk_802938FC.cpp). Placeholder names throughout.

class Struct_8028BA9C;

// The Dutchman's object (type 0x84): it makes the Dutchman's part
class Struct_802938FC : public Struct_80027A14 {
public:
    Struct_802938FC(const Struct_80026CAC& h);
    virtual ~Struct_802938FC();
    // Sets it up in world from data (and gives it its part)
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Frees it
    virtual void fn_vt0C();
    // Its type (defined at the start of unk_8028FAF4.cpp)
    virtual unsigned int fn_vt44();
};

// o's Dutchman part
Struct_8028BA9C* fn_80293A30(Struct_80021F3C* o);

#endif
