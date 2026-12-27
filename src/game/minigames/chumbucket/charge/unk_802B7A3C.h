#ifndef GAME_UNK_802B7A3C_H
#define GAME_UNK_802B7A3C_H

#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/chumbucket/charge/unk_802B6AFC.h"

// Charge!: The part of the object of type 0x91 (unk_802B7A3C.cpp). The names are made up.

class gmMachine;

// The data the object is made from
struct Struct_802B7AA4_Data : public Struct_80022270 {
    /* 0x60 */ char unk60[0x18];
    /* 0x78 */ const char* unk78[3];  // the three flattening objects' names
};

// Watches three flattening objects, and calls OnActivate and OnDeactivate as they come to share a
// checkpoint and stop
class Struct_802B7AA4 : public Struct_8002CE84 {
public:
    // inlined into the maker; it has no address of its own
    Struct_802B7AA4() : Struct_8002CE84(0, 4, 0)
    {
        for (int i = 0; i < 3; i++) {
            fn_setSlot(unk34, i, 0);
        }
        unk40[0] = 0;
    }
    virtual ~Struct_802B7AA4();
    virtual void fn_vt2C(float dt);
    virtual bool fn_vt14();
    virtual void fn_vt0C();

    /* 0x28 */ const char* unk28[3];  // the objects' names
    /* 0x34 */ Struct_80026CAC unk34[3];
    /* 0x40 */ char unk40[0x10];  // the checkpoint it's active for
};

// Makes one on o
Struct_802B7AA4* fn_802B7AA4(Struct_80021F3C* o, Struct_80022270* data);
// Registers the scripts' functions for type 0x91 (there are none)
void fn_802B8338(gmMachine* a_machine);

#endif
