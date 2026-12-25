#ifndef GAME_UNK_8028B908_H
#define GAME_UNK_8028B908_H

#include "engine/objects/unk_80027A14.h"

// Loot Scootin': The claw (unk_8028B908.cpp): the object the claw's mode part (unk_8028BA9C.cpp)
// runs on. Placeholder names throughout.

class Struct_8028FAF4;

// The object the manager part runs on
class Struct_8028B908 : public Struct_80027A14 {
public:
    Struct_8028B908(const Struct_80026CAC& h);
    virtual ~Struct_8028B908();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt28();
    // 0x8028BA84
    virtual unsigned int fn_vt44() { return 0x83; }

    Struct_8028FAF4* fn_8028BA7C() const;
};

#endif
