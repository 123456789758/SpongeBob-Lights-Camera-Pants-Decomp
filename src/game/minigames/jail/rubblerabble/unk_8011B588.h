#ifndef GAME_UNK_8011B588_H
#define GAME_UNK_8011B588_H

#include "game/players/unk_800B608C.h"

// Rubble Rabble: The player's object (unk_8011B588.cpp): a player object (type 0x22's kind) of type
// 0x3D whose mode part is the characters' behaviour part (unk_80117940.cpp), made from its data.
// The names are made up.

// The objects of type 0x3D: a player object (type 0x22's kind) whose mode part is the characters'
// behaviour part (Struct_80117AE0), made from its data. The names are made up.
class Struct_8011B588 : public Struct_800B73C8 {
public:
    Struct_8011B588(const Struct_80026CAC& h);
    virtual ~Struct_8011B588();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
