#ifndef GAME_UNK_8011780C_H
#define GAME_UNK_8011780C_H

#include "engine/objects/unk_80027A14.h"

// Tethered & Weathered: The tumbleweed manager's object (unk_8011780C.cpp): the object of type
// 0x3C, whose mode part is the manager (unk_8011154C.cpp). Placeholder names throughout.

// The objects of type 0x3C: the tumbleweed manager's object, whose mode part is the manager
class Struct_8011780C : public Struct_80027A14 {
public:
    Struct_8011780C(const Struct_80026CAC& h);
    virtual ~Struct_8011780C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
