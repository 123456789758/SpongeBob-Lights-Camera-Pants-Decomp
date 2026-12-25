#ifndef GAME_UNK_802B6858_H
#define GAME_UNK_802B6858_H

#include "game/objects/unk_80127590.h"

// Charge!: The flattening charge object (type 0x90, unk_802B6858.cpp), whose part is in
// unk_802B6AFC.cpp. The names are made up.

// The flattening object (type 0x90)
class Struct_802B6858 : public Struct_80127590 {
public:
    Struct_802B6858(const Struct_80026CAC& h, int type);
    virtual ~Struct_802B6858();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x802B6990
    virtual unsigned int fn_vt44() { return 0x90; }
};

#endif
