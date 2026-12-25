#ifndef GAME_UNK_8014DA88_H
#define GAME_UNK_8014DA88_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Goo-ladiators: The pinball table's object (type 0x49, unk_8014DA88.cpp). Placeholder names
// throughout.

// The pinball table's object (type 0x49): it makes the part that keeps the pinballs
class Struct_8014DA88 : public Struct_80027A14 {
public:
    Struct_8014DA88(const Struct_80026CAC& h);
    virtual ~Struct_8014DA88();
    // Sets it up in world from data (and gives it its part)
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Loads it and unloads it
    virtual bool fn_vt34();
    // Frees it
    virtual void fn_vt0C();
    // Its type
    // 0x8014DBC4
    virtual unsigned int fn_vt44() { return 0x49; }
};

#endif
