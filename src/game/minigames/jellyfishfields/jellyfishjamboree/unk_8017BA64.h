#ifndef GAME_UNK_8017BA64_H
#define GAME_UNK_8017BA64_H

#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80027A14.h"

// Jellyfish Jamboree: The jellyfish manager's object, type 0x55 (unk_8017BA64.cpp). Placeholder
// names throughout.

class Struct_8018507C;

// The object the jellyfish manager's part hangs on
class Struct_8017BA64 : public Struct_80027A14 {
public:
    Struct_8017BA64(const Struct_80026CAC& h);
    virtual ~Struct_8017BA64();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

// The manager object's part
Struct_8018507C* fn_8017BBA0(Struct_80021F3C* o);

#endif
