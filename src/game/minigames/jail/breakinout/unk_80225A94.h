#ifndef GAME_UNK_80225A94_H
#define GAME_UNK_80225A94_H

#include "engine/objects/unk_80027A14.h"

// Breakin' Out: The watch lights (unk_80225A94.cpp): the object, which keeps a mode part made from
// its data. The names are made up.

class Struct_8023009C;

// What a light is made from
struct Struct_80225A94_Data : public Struct_80027AC4 {};

// A watch light (type 0x75)
class Struct_80225A94 : public Struct_80027A14 {
public:
    Struct_80225A94(const Struct_80026CAC& h);
    virtual ~Struct_80225A94();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt28();
    // Its mode part
    Struct_8023009C* fn_80225C28() const;
    // 0x80225C30
    // Its type
    virtual unsigned int fn_vt44() { return 0x74; }
};

#endif
