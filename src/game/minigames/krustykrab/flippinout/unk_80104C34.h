#ifndef GAME_UNK_80104C34_H
#define GAME_UNK_80104C34_H

#include "game/players/unk_800B608C.h"

// Flippin' Out: The character behind the kitchen's bench (unk_80104C34.cpp): the object of type
// 0x38. Placeholder names throughout.

class Struct_80104C34 : public Struct_800B73C8 {
public:
    Struct_80104C34(const Struct_80026CAC& h);
    virtual ~Struct_80104C34();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80104D70
    virtual unsigned int fn_vt44() { return 0x38; }
};

#endif
