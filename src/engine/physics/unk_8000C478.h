#ifndef ENGINE_UNK_8000C478_H
#define ENGINE_UNK_8000C478_H

#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/physics/unk_80011A1C.h"
#include "engine/physics/unk_8000DCDC.h"

// A node of the collision mesh data's tree of boxes: its box (min, max) and its two children
// (node indices, or -2 - a triangle index for triangles; -1 for none)
struct Struct_8000E390 {
    // The box's center and half extents
    void fn_box(Struct_80007C74* c, Struct_80007C74* e) const {
        e->x = unkC.x - unk0.x;
        e->y = unkC.y - unk0.y;
        e->z = unkC.z - unk0.z;
        *e *= 0.5f;
        c->x = unk0.x + e->x;
        c->y = unk0.y + e->y;
        c->z = unk0.z + e->z;
    }

    // Whether the box overlaps the box with center c and half extents e
    bool fn_overlaps(const Struct_80007C74* c, const Struct_80007C74* e) const {
        if (c->x - e->x > unkC.x || c->x + e->x < unk0.x) {
            return false;
        }
        if (c->y - e->y > unkC.y || c->y + e->y < unk0.y) {
            return false;
        }
        if (c->z - e->z > unkC.z || c->z + e->z < unk0.z) {
            return false;
        }
        return true;
    }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ short unk18;
    /* 0x1A */ short unk1A;
};

// A box query against collision mesh data: the box (unk0/unkC), the same box in the mesh's space
// (unk18/unk24), and the transform placing the mesh (0 if it's in world space)
struct Struct_8000F02C {
    Struct_8000F02C() { unk30 = 0; }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80007C74 unk18;
    /* 0x24 */ Struct_80007C74 unk24;
    /* 0x30 */ const Struct_80007BC8* unk30;
};

// A swept sphere or box query against collision mesh data: the segment (unk0 to unkC, unk18 the
// way from one to the other), the box covering it (unk24 to unk30), the radius in each axis or the
// box's half extents, the transform placing the mesh (0 if none) and the hit to fill in
struct Struct_80010804 {
    Struct_80010804() { unk48 = 0; }

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80007C74 unk18;
    /* 0x24 */ Struct_80007C74 unk24;
    /* 0x30 */ Struct_80007C74 unk30;
    /* 0x3C */ Struct_80007C74 unk3C;
    /* 0x48 */ const Struct_80007BC8* unk48;
    /* 0x4C */ struct Struct_8000A870* unk4C;
};

// Whether two boxes (centers and half extents) overlap
inline bool fn_overlap(const Struct_80007C74* ca, const Struct_80007C74* ea,
                       const Struct_80007C74* cb, const Struct_80007C74* eb) {
    if (fabsf(ca->x - cb->x) > eb->x + ea->x) {
        return false;
    }
    if (fabsf(ca->y - cb->y) > eb->y + ea->y) {
        return false;
    }
    if (fabsf(ca->z - cb->z) > eb->z + ea->z) {
        return false;
    }
    return true;
}

// A triangle (or polygon) of collision mesh data: flags (the low byte picks its material, the
// next 6 bits its color), its plane, and where its vertex indices start and how many there are
struct Struct_8000E1E8 {
    /* 0x00 */ unsigned short unk0;
    /* 0x02 */ unsigned short unk2;
    /* 0x04 */ unsigned short unk4;
    /* 0x06 */ unsigned short unk6;
};

// A color (red, green, blue, alpha), also handled as one word
union Struct_8000E068 {
    /* 0x00 */ unsigned char bytes[4];
    /* 0x00 */ unsigned int word;
};

// A polygon as the mesh data hands it out: normal, vertices (in a shared buffer) and their
// count, material, flags and color
struct Struct_8000DBA0 {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74* unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ unsigned short unk18;
    /* 0x1C */ Struct_8000E068 unk1C;
};

// Collision mesh data (unk_8000C478.cpp), shared and reference counted (unk6C): vertices (unk50),
// triangles (unk58) with their planes (unk5C), and a tree of boxes over them (unk60), all in one
// block (unk4C). Its box is unk18/unk24.
class Struct_8000C478 {
public:
    Struct_8000C478();
    ~Struct_8000C478();
    // Takes and drops a reference (the last one deletes it)
    void fn_8000C514();
    void fn_8000C524();
    // Frees the block
    void fn_8000C570();
    // Writes (write true) or reads the data
    bool fn_8000C5B0(RwStream* stream, bool write);
    // The size written
    int fn_8000CACC();
    // Lays out the block for the counts read
    void fn_8000E270();
    // The tests, in the mesh's own space (m places the mesh, inv is its inverse)
    bool fn_8000CB28(const Struct_80007C74* p0, const Struct_80007C74* p1, void* out);
    bool fn_8000CBEC(const Struct_80007C74* point, void* out, float radius);
    bool fn_8000CCC4(const Struct_80007C74* center, const Struct_80007C74* extent, void* out);
    bool fn_8000CDDC(const Struct_80007C74* center, const Struct_80007C74* extent,
                     const Struct_80007BC8* m, const Struct_80007BC8* inv, void* out);
    bool fn_8000CF94(const Struct_80007C74* p0, const Struct_80007C74* p1,
                     struct Struct_8000A870* hit);
    bool fn_8000D068(const Struct_80007C74* p0, const Struct_80007C74* p1,
                     struct Struct_8000A870* hit, float radius);
    bool fn_8000D280(const Struct_80007C74* p0, const Struct_80007C74* p1,
                     struct Struct_8000A870* hit, const Struct_80007BC8* m,
                     const Struct_80007BC8* inv, float radius);
    bool fn_8000D644(const Struct_80007C74* p0, const Struct_80007C74* p1,
                     const Struct_80007C74* extent, struct Struct_8000A870* hit);
    bool fn_8000D864(const Struct_80007C74* p0, const Struct_80007C74* p1,
                     const Struct_80007C74* extent, struct Struct_8000A870* hit,
                     const Struct_80007BC8* m, const Struct_80007BC8* inv);
    // Triangle i as a polygon (placed by m)
    bool fn_8000DBA0(int i, Struct_8000DBA0* out) const;
    bool fn_8000DCDC(int i, Struct_8000DBA0* out, const Struct_80007BC8* m) const;
    // Draws the triangles; color is for those without their own
    void fn_8000E068(const Struct_8000E068* arg, const Struct_80007BC8* m);
    // Copies triangle i's vertices to the shared buffer (count set to how many)
    Struct_80007C74* fn_8000E1E8(int i, int* count) const;
    // Triangle i's material (0 if it has none) and color (false if it has none)
    int fn_material(int i) const {
        return i < (int)unk44 ? unk64[i] : 0;
    }
    bool fn_color(unsigned int i, Struct_8000E068* c) const {
        if (i < unk48) {
            c->bytes[0] = unk68[i * 3];
            c->bytes[1] = unk68[i * 3 + 1];
            c->bytes[2] = unk68[i * 3 + 2];
            c->bytes[3] = 0xFF;
            return true;
        }
        return false;
    }
    // The tree walks under node
    bool fn_8000E390(const Struct_8000E390* node, const Struct_80007C74* p0, const Struct_80007C74* p1,
                     const Struct_80007C74* d, Struct_80009A94<int>* out, bool* hit);
    void fn_8000EA0C(const Struct_8000E390* node, const Struct_80007C74* p0, const Struct_80007C74* p1,
                     const Struct_80007C74* d, struct Struct_8000A870* hit);
    bool fn_8000F02C(const Struct_8000E390* node, Struct_8000F02C* q, Struct_80009A94<int>* out,
                     bool* hit);
    bool fn_800103BC(const Struct_8000E390* node, const Struct_80007C74* c, const Struct_80007C74* r,
                     Struct_80009A94<int>* out, bool* hit);
    void fn_8000F8E8(const Struct_8000E390* node, Struct_80010804* q);
    // The swept box (q) against triangle i: true if it hits sooner than q's hit so far
    bool fn_8000FE3C(int i, Struct_80010804* q);
    void fn_80010804(const Struct_8000E390* node, Struct_80010804* q);
    bool fn_80010D58(int i, Struct_80010804* q);

    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ Struct_80007C74 unk18; // center
    /* 0x24 */ Struct_80007C74 unk24; // half extents
    /* 0x30 */ unsigned int unk30;
    /* 0x34 */ unsigned int unk34;
    /* 0x38 */ unsigned int unk38;
    /* 0x3C */ unsigned int unk3C;
    /* 0x40 */ unsigned int unk40;
    /* 0x44 */ unsigned int unk44;
    /* 0x48 */ unsigned int unk48;
    /* 0x4C */ char* unk4C;
    /* 0x50 */ Struct_80007C74* unk50;
    /* 0x54 */ unsigned short* unk54;
    /* 0x58 */ Struct_8000E1E8* unk58;
    /* 0x5C */ Struct_8000DCDC* unk5C;
    /* 0x60 */ Struct_8000E390* unk60;
    /* 0x64 */ int* unk64;
    /* 0x68 */ unsigned char* unk68;
    /* 0x6C */ int unk6C;
};

#endif
