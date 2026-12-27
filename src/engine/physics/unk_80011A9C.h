#ifndef ENGINE_UNK_80011A9C_H
#define ENGINE_UNK_80011A9C_H

#include "engine/unk_types.h"

// A link of a rope: the two points it joins and the length it keeps between them
struct Struct_800121FC {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ float unk8;
};

// A rope (unk_80011A9C.cpp): points joined by links, moved by Verlet integration under a constant
// force. Its first point is held at unk4C and, if unk68 is set, its last at unk58.
class Struct_80011A9C {
public:
    // A rope of links links, each length long, solved iterations times a step
    Struct_80011A9C(unsigned int links, const Struct_80007C74* force, float length, int iterations);
    ~Struct_80011A9C();
    // Holds the ends at a and b and lays the rope out straight between them
    void fn_80011D38(Struct_80007C74* a, Struct_80007C74* b);
    // Steps the rope on by dt
    void fn_80011E50(float dt);

    // Moves each point on by its velocity (from its last position) and force
    void fn_80011E9C(float dt);
    // Pulls the points back to their links' lengths and holds the ends
    void fn_80011F64();
    // Sets every point's force to unk40
    void fn_800121B8();

    /* 0x00 */ Struct_80009A94<Struct_80007C74> unk0;  // the points
    /* 0x10 */ Struct_80009A94<Struct_80007C74> unk10; // where they were a step ago
    /* 0x20 */ Struct_80009A94<Struct_80007C74> unk20; // the force on each
    /* 0x30 */ Struct_80009A94<Struct_800121FC> unk30; // the links
    /* 0x40 */ Struct_80007C74 unk40;
    /* 0x4C */ Struct_80007C74 unk4C;
    /* 0x58 */ Struct_80007C74 unk58;
    /* 0x64 */ int unk64;
    /* 0x68 */ bool unk68;
};

#endif
