#ifndef ENGINE_UNK_8001EBCC_H
#define ENGINE_UNK_8001EBCC_H

#include "engine/physics/unk_80013D40.h"
#include "engine/util/unk_8009A140.h"
#include "engine/util/unk_8001FEB4.h"

// The game's collision world (unk_8001EBCC.cpp): the collision world split into rooms joined by
// portals, and the collision materials. Placeholder names throughout.

// A collision material: its name (and the name's hash, which the materials are sorted by), whether
// it can be climbed and hung from, its friction, and whether things bounce off it
struct Struct_8001EBCC_Material {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ Struct_8009A2A8 unk4;
    /* 0x08:0 */ unsigned int unk8_80 : 1;
    /* 0x08:1 */ unsigned int unk8_40 : 1;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ bool unk14;
    /* 0x18 */ Struct_8009A2A8 unk18;
    /* 0x1C */ int unk1C;
};

// A plane: its normal, and how far along it the plane is from the origin
struct Struct_8001EBCC_Plane {
    // How far p is in front of the plane
    float fn_distance(const Struct_80007C74& p) const { return fn_dot(unk0, p) - unkC; }

    /* 0x00 */ Struct_800059D4 unk0;
    /* 0x0C */ float unkC;
};

// A portal out of a room: a polygon (unk8 vertices) in a plane, the room on the other side (its
// index, -1 for none), its name and its flags (1 closed)
struct Struct_8001EBCC_Portal {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_800059D4* unkC;
    /* 0x10 */ Struct_8001EBCC_Plane unk10;
    /* 0x20 */ int unk20;
    /* 0x24 */ const char* unk24;
    /* 0x28 */ unsigned int unk28;
};

class Struct_80021F3C;
// A room (unk_8006E550.h): the collision world's indexes are keyed by them
class Struct_8006E550;

// The rooms
struct Struct_8001EBCC_World {
    /* 0x00 */ int unk0[8];
    /* 0x20 */ Struct_8006E550** unk20;
};

// The collision world, searching the room a query is in and the one through a portal it reaches
class Struct_8001ED98 : public Struct_800146B8 {
public:
    Struct_8001ED98(Struct_8001EBCC_World* world);

    virtual bool fn_8001F04C(unsigned int key, const Struct_80007C74* p0, const Struct_80007C74* p1);
    virtual bool fn_8001F248(unsigned int key, const Struct_80007C74* center,
                         const Struct_80007C74* extent);
    virtual bool fn_8001F3D0(unsigned int key, const Struct_80007C74* old,
                         const Struct_80007C74* center, const Struct_80007C74* extent,
                         unsigned int* keys, int* count);
    virtual bool fn_8001F720(Struct_80009DAC* o, bool added);
    virtual ~Struct_8001ED98();

    // The room a move from p0 to p1 in room ends up in
    Struct_8006E550* fn_8001EEA8(Struct_8006E550* room, const Struct_80007C74& p0,
                                      const Struct_80007C74& p1);
    // The material with the given name's hash (0 if none)
    Struct_8001EBCC_Material* fn_8001F7B8(unsigned int hash) const;
    // Adds m (false if there's one with its name already)
    bool fn_8001F808(Struct_8001EBCC_Material* m);
    // Loads the materials
    void fn_8001F934();
    int fn_segmentRooms(unsigned int room, const Struct_80007C74* p0, const Struct_80007C74* p1,
                        unsigned int* rooms);
    int fn_boxRooms(unsigned int room, const Struct_80007C74* center, const Struct_80007C74* extent,
                    unsigned int* rooms);

    /* 0x140 */ Struct_8001FEB4<Struct_8001EBCC_Material> unk140;
    /* 0x150 */ Struct_8001EBCC_World* unk150;
};

#endif
