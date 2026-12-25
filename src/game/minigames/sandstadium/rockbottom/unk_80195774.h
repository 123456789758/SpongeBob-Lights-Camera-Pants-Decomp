#ifndef GAME_UNK_80195774_H
#define GAME_UNK_80195774_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/util/unk_8009A140.h"

// Rock Bottom: The stage object, type 0x5C (unk_80195774.cpp). Placeholder names throughout.

// A music game stage (object type 0x5C)
class Struct_80195774 : public Struct_80021F3C {
public:
    Struct_80195774(const Struct_80026CAC& h);
    virtual ~Struct_80195774();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    // 0x801958E0
    virtual unsigned int fn_vt44() { return 0x5C; }

    /* 0x70 */ Struct_8009A2A8 unk70;
};

#endif
