#ifndef GAME_UNK_80104A9C_H
#define GAME_UNK_80104A9C_H

#include "engine/objects/unk_80021BB0.h"

// Flippin' Out: The kitchen's bench object (unk_80104A9C.cpp): the object of type 0x39 the bench
// game is made as. Placeholder names throughout.

// The bench object (type 0x39), and the character behind it (type 0x38)
class Struct_80104A9C : public Struct_80021F3C {
public:
    Struct_80104A9C(const Struct_80026CAC& h);
    virtual ~Struct_80104A9C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80104C1C
    virtual unsigned int fn_vt44() { return 0x39; }
};

#endif
