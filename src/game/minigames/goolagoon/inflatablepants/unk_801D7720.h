#ifndef GAME_UNK_801D7720_H
#define GAME_UNK_801D7720_H

#include "engine/objects/parts/unk_8002A6E8.h"

class Struct_80021F3C;

// Inflatable Pants: The part that gives an object's skins a second set of animation data and blends
// toward it (unk_801D7720.cpp). The names are made up.

// What the skin's animation is taken from (only the part used; what it is isn't known)
struct Struct_801D780C_Source {
    /* 0x00 */ char unk0[0x28];
    /* 0x28 */ void* unk28;
};

struct Struct_801D780C_Anim {
    /* 0x00 */ Struct_801D780C_Source* unk0;
};

// Gives a second set of skin animation data and a blend amount to an object's skins
class Struct_801D7720 {
public:
    Struct_801D7720();
    // 0x801B992C
    virtual ~Struct_801D7720() {
    }
    // Sets the blend of o's skins toward anim's data (none when anim is 0)
    void fn_801D780C(float t, Struct_80021F3C* o, Struct_801D780C_Anim* anim);
    // Gives the data h to every skin in clump
    void fn_801D78F4(RpClump* clump, void* h);

    /* 0x04 */ void* unk4;
    // How many skins were given the data
    /* 0x08 */ int unk8;
    /* 0x0C */ float unkC;
};

#endif
