#ifndef GAME_UNK_802B0A50_H
#define GAME_UNK_802B0A50_H

#include "engine/objects/unk_80021BB0.h"

// The progress map's object (unk_802B0A50.cpp), whose part is in unk_802B0BE8.cpp. The names are
// made up.

// The object with a progress map
class Struct_802B0A50 : public Struct_80021F3C {
public:
    Struct_802B0A50(const Struct_80026CAC& h);
    virtual ~Struct_802B0A50();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
