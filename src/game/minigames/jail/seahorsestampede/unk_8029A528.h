#ifndef GAME_UNK_8029A528_H
#define GAME_UNK_8029A528_H

#include "engine/objects/unk_80027A14.h"

// Seahorse Stampede: The ball object (unk_8029A528.cpp), whose mode part, the game, is in
// unk_8029A7D0.cpp. The names are made up.

// The ball object's type
class Struct_8029A528 : public Struct_80027A14 {
public:
    Struct_8029A528(const Struct_80026CAC& h);
    virtual ~Struct_8029A528();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
