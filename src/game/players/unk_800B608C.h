#ifndef GAME_UNK_800B608C_H
#define GAME_UNK_800B608C_H

#include "engine/objects/unk_80027A14.h"

class Struct_800CACC4;

// The player object types. The names are made up.

// The player object (the one the scripts give health, power and an inventory): it's made as an
// object of type 2 (with its parts' data), and has health and power between 0 and 1 and an
// inventory
class Struct_800B608C : public Struct_80027A14 {
public:
    Struct_800B608C(const Struct_80026CAC& h, int type);
    virtual ~Struct_800B608C();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x800B71C4
    virtual unsigned int fn_vt44() { return 0x20; }
    // Calls its script's OnDeath and OnRespawn
    virtual void fn_vt4C();
    virtual void fn_vt50();
    // Adds to its health and its power (false when it's died)
    virtual bool fn_vt54(float d);
    virtual bool fn_vt58(float d);

    // Whether it can't be hurt
    /* 0x70 */ bool unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ float unk78;
    // What it's carrying
    /* 0x7C */ Struct_800CACC4* unk7C;
};

// A player object type (type 0x22) that keeps its mode part made from its data (the part is made
// by its own unit). The names are made up.
class Struct_800B73C8 : public Struct_800B608C {
public:
    Struct_800B73C8(const Struct_80026CAC& h, int type);
    virtual ~Struct_800B73C8();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    // 0x800B7684
    virtual unsigned int fn_vt44() {
        return 0x22;
    }
    // Passes on to the base and does nothing more
    virtual void fn_vt4C();
    virtual void fn_vt50();
    virtual bool fn_vt54(float d);
    virtual bool fn_vt58(float d);
    // Makes its mode part when the data's type is its own
    virtual void fn_vt5C(Struct_80022270* data);
    // Gives the animation blender the name its mode part has
    void fn_800B763C();
};

// Registers the object's script functions
void fn_800B7194(gmMachine* a_machine);

#endif
