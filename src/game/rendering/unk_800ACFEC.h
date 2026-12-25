#ifndef GAME_UNK_800ACFEC_H
#define GAME_UNK_800ACFEC_H

#include "engine/util/unk_8009A140.h"

// The animated materials' tables (unk_800ACFEC.cpp): the manager keeps a table of its materials by
// pointer and another by name. Placeholder names throughout.

struct Struct_800ABC78_Entry;

// A material in the table by pointer: the material, what holds it, and the next with the same hash
struct Struct_800AD16C_Node {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ Struct_800ABC78_Entry* unk4;
    /* 0x08 */ Struct_800AD16C_Node* unk8;
};

// The table of the manager's materials by the material's address (each chain is kept in order)
class Struct_800AD16C {
public:
    Struct_800AD16C(int size);
    ~Struct_800AD16C();
    // Finds the entry of a material (0 if there isn't one)
    Struct_800ABC78_Entry** fn_800AD234(const unsigned int* key);
    // Takes one out (false if there isn't one)
    bool fn_800AD294(const unsigned int* key);
    // Puts one in (false if there already is one)
    bool fn_800AD328(const unsigned int* key, Struct_800ABC78_Entry* const* value);
    // Takes them all out
    void fn_800AD3FC();

    /* 0x00 */ Struct_800AD16C_Node** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

// A material in the table by name
struct Struct_800AD0B4_Node {
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ Struct_800ABC78_Entry* unk4;
    /* 0x08 */ Struct_800AD0B4_Node* unk8;
};

// The table of the manager's materials by the name of their textures
class Struct_800ACFEC {
public:
    Struct_800ACFEC(int size);
    ~Struct_800ACFEC();
    Struct_800ABC78_Entry** fn_800AD0B4(const Struct_8009A2A8* key);
    bool fn_800AD478(const Struct_8009A2A8* key);
    bool fn_800AD56C(const Struct_8009A2A8* key, Struct_800ABC78_Entry* const* value);
    void fn_800AD670();

    /* 0x00 */ Struct_800AD0B4_Node** unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};

#endif
