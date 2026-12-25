#ifndef GAME_UNK_802AA500_H
#define GAME_UNK_802AA500_H

#include "engine/objects/unk_80027A14.h"

// The collection browser's object (unk_802AA500.cpp), whose mode part is in unk_802A6F78.cpp.
// Names are made up.

// The object that shows the collection browser (object type 0x88)
class Struct_802AA500 : public Struct_80027A14 {
public:
    Struct_802AA500(const Struct_80026CAC& h);
    virtual ~Struct_802AA500();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
