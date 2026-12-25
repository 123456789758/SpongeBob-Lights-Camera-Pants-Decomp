#ifndef GAME_UNK_801958F8_H
#define GAME_UNK_801958F8_H

#include "engine/objects/unk_80021BB0.h"
#include "game/players/unk_800B608C.h"

// Rock Bottom: A player's place (object type 0x5B, unk_801958F8.cpp). Placeholder names throughout.

// A player's place in the music game (object type 0x5B)
class Struct_801958F8 : public Struct_800B73C8 {
public:
    Struct_801958F8(const Struct_80026CAC& h);
    virtual ~Struct_801958F8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80195A64
    virtual unsigned int fn_vt44() { return 0x5B; }
    // Gives it its player part
    virtual void fn_vt5C(Struct_80022270* data);
};

#endif
