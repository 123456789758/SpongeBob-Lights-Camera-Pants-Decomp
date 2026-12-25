#ifndef GAME_UNK_800DF2A8_H
#define GAME_UNK_800DF2A8_H

#include "game/players/unk_800B608C.h"

// The object type that has a single-animation part (unk_800DF2A8.cpp; the part is in
// unk_800DF3FC.h). Placeholder names throughout.

// An object of the type that has the single-animation part
class Struct_800DF2A8 : public Struct_800B73C8 {
public:
    Struct_800DF2A8(const Struct_80026CAC& h);
    virtual ~Struct_800DF2A8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
