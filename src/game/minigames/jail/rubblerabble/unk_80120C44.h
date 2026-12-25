#ifndef GAME_UNK_80120C44_H
#define GAME_UNK_80120C44_H

#include "engine/objects/unk_80027A14.h"

// Rubble Rabble: The rock conveyer's object (unk_80120C44.cpp): the object of type 0x3E, whose mode
// part is the conveyer (made by fn_8011C0A4 in unk_8011BED4.cpp). Placeholder names throughout.

// The object of type 0x3E, an object with more parts (its mode part is the conveyer, made by
// fn_8011C0A4 in unk_8011BED4.cpp)
class Struct_80120C44 : public Struct_80027A14 {
public:
    Struct_80120C44(const Struct_80026CAC& h);
    virtual ~Struct_80120C44();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x80120D80
    // Its type
    virtual unsigned int fn_vt44() { return 0x3E; }
};

#endif
