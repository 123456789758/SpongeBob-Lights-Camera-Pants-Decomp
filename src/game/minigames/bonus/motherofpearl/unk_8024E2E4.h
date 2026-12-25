#ifndef GAME_UNK_8024E2E4_H
#define GAME_UNK_8024E2E4_H

#include "game/objects/unk_80127590.h"

// Mother of Pearl: The Clamu's object (type 0x7F, unk_8024E2E4.cpp), whose mode part is in
// unk_8024E434.cpp. The names are made up.

// The object of type 0x7F: its mode part is the Clamu part
class Struct_8024E2E4 : public Struct_80127590 {
public:
    Struct_8024E2E4(const Struct_80026CAC& h, int type);
    virtual ~Struct_8024E2E4();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
