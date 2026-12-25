#ifndef GAME_UNK_80209A88_H
#define GAME_UNK_80209A88_H

#include "game/players/unk_800B608C.h"

// Beats Me: The object players join the beat match as (unk_80209A88.cpp). The names are made up.

// A player of the beat match (type 0x6A)
class Struct_80209A88 : public Struct_800B73C8 {
public:
    Struct_80209A88(const Struct_80026CAC& h);
    virtual ~Struct_80209A88();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt30();
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    // 0x80209C9C
    virtual unsigned int fn_vt44() { return 0x6A; }

    // 0x80209C90
    // Its mode part
    Struct_8002CE84* fn_80209C90();
    // 0x80209C98
    void fn_80209C98();
};

// The player handle is for, looked up by a copy of it (0 if that's been freed)
inline Struct_80209A88* fn_getPlayer(const Struct_80026CAC& handle) {
    Struct_80026CAC h(handle);
    Struct_80021F3C* o = fn_getObject(h);
    if (o != 0) {
        return static_cast<Struct_80209A88*>(o);
    }
    return 0;
}

#endif
