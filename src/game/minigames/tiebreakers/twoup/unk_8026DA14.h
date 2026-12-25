#ifndef GAME_UNK_8026DA14_H
#define GAME_UNK_8026DA14_H

#include "engine/objects/unk_80027A14.h"

// Two Up: The object type (0x7A) whose mode part is the manager (unk_8026DA14.cpp). The names are
// made up.

struct Struct_80022270;
class Struct_8005DF84;

// An object whose mode part is made by fn_8026A730 (unk_8026A104.cpp)
class Struct_8026DA14 : public Struct_80027A14 {
public:
    Struct_8026DA14(const Struct_80026CAC& h);
    virtual ~Struct_8026DA14();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x8026DB20
    virtual void fn_vt0C() { Struct_80021F3C::fn_vt0C(); }
    // 0x8026DB40
    virtual unsigned int fn_vt44() { return 0x7A; }

    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
};

#endif
