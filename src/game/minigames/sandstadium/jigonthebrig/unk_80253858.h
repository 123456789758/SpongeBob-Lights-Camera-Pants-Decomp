#ifndef GAME_UNK_80253858_H
#define GAME_UNK_80253858_H

#include "game/players/unk_800B608C.h"

// Jig on the Brig: The object type that makes the manager's part (unk_80253858.cpp). The names are
// made up.

// The object type that makes a dance manager's part (type 0x81)
class Struct_80253858 : public Struct_800B73C8 {
public:
    Struct_80253858(const Struct_80026CAC& h);
    virtual ~Struct_80253858();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual unsigned int fn_vt44();
};

#endif
