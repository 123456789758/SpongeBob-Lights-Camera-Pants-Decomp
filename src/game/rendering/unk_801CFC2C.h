#ifndef GAME_UNK_801CFC2C_H
#define GAME_UNK_801CFC2C_H

#include "engine/objects/unk_8002780C.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/text/unk_800A14C0.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/unk_80021BB0.h"

// The classes of unk_801CFC2C.cpp: what blob shadows are cast by, and what keeps and draws them.
// The names are made up.

struct RpClump;
struct RpWorld;
struct RwCamera;
struct RwRaster;
struct RwTexture;
class Struct_80009DAC;
class Struct_80042090;

class Struct_801CFC2C;
struct Struct_801CFCCC;

// Where a walk over the hash table is
struct Struct_801D1A50 {
    /* 0x00 */ class Struct_801D18C8* unk0;
    /* 0x04 */ Struct_801CFCCC* unk4;  // the next node
    /* 0x08 */ unsigned int unk8;      // and the next bucket
};

// A hash table of nodes linked through their first word, each bucket sorted by key
class Struct_801D18C8 {
public:
    Struct_801D18C8(unsigned int size);
    ~Struct_801D18C8();

    // Adds n (giving the node with its key, without adding, if there is one)
    Struct_801CFCCC* fn_801D198C(Struct_801CFCCC* n);
    // Takes n out
    Struct_801CFCCC* fn_801D19F4(Struct_801CFCCC* n);
    // Takes out the walk's next node, moving the walk on
    Struct_801CFCCC* fn_801D1A50(Struct_801D1A50* it);
    // The node with the key (0 if none)
    Struct_801CFCCC* fn_801D1B0C(const unsigned int& key);

    /* 0x00 */ Struct_801CFCCC** unk0;  // the buckets
    /* 0x04 */ int unk4;                // how many nodes there are
    /* 0x08 */ unsigned int unk8;       // and buckets (a power of two)
};

// One shadow kept by the manager (a node of its hash table, keyed by what casts it)
struct Struct_801CFCCC {
    Struct_801CFCCC() {
        // NON-MATCHING: first draft
        unk1C = 0.0f;
        unk8 = 0;
        unkC = 0;
        unk20 = 0;
        unk24 = 0;
    }
    ~Struct_801CFCCC();
    // Sets what casts it
    void fn_801CFCCC(Struct_801CFC2C* caster);

    /* 0x00 */ Struct_801CFCCC* unk0;  // the next node in its bucket
    /* 0x04 */ Struct_801CFCCC* unk4;
    /* 0x08 */ struct Struct_801CFEFC_Tri* unk8;  // the triangles it's drawn on
    /* 0x0C */ unsigned int unkC;      // and how many there are
    /* 0x10 */ Struct_80007C74 unk10;  // where it was last made
    /* 0x1C */ float unk1C;            // and its radius then (0: not made yet)
    /* 0x20 */ Struct_801CFC2C* unk20;
    /* 0x24 */ unsigned int unk24;  // the key: what casts it
};

// Something that casts a blob shadow
class Struct_801CFC2C {
public:
    Struct_801CFC2C();
    virtual ~Struct_801CFC2C();
    // The texture its model was rendered into (a RwTexture)
    virtual void* fn_vt0C_Shadow() = 0;
    // Whether its shadow is to be drawn
    virtual bool fn_vt10_Shadow() = 0;
    // Where it is
    virtual void fn_vt14_Shadow(Struct_80007C74* pos) = 0;
    // The room it's in
    virtual Struct_8006E550* fn_vt18_Shadow() = 0;
    // Its matrix
    virtual RwMatrix* fn_vt1C_Shadow() = 0;
    // Scales its shadow's size
    virtual void fn_vt20_Shadow(float* x, float* y);
    // Renders its model into its texture, using camera
    virtual void fn_vt24_Shadow(RwCamera* camera);

    /* 0x04 */ unsigned char unk4;   // its width (in 1/255 units)
    /* 0x05 */ unsigned char unk5;   // and depth
    /* 0x06 */ unsigned short unk6;  // and height
    /* 0x08 */ float unk8;           // how near the camera its shadow starts to fade
    /* 0x0C */ float unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ Struct_801CFCCC* unk14;  // its shadow
};

// A triangle a shadow falls on: its corners and its normal
struct Struct_801CFEFC_Tri {
    /* 0x00 */ Struct_80007C74 unk0[3];
    /* 0x24 */ Struct_80007C74 unk24;
};

// Keeps and draws the blob shadows
class Struct_801CFCE0 {
public:
    Struct_801CFCE0();
    virtual ~Struct_801CFCE0();

    // Draws the shadows
    void fn_801CFEFC();
    // Adds a shadow for caster, and takes it away
    void fn_801D15DC(Struct_801CFC2C* caster);
    void fn_801D1688(Struct_801CFC2C* caster);
    // Takes away all the shadows
    void fn_801D1710();

    /* 0x04 */ Struct_801D18C8 unk4;
    // Kept between frames so they aren't allocated each time: the polygons of an object that are
    // under a shadow, the triangles collected for it, the vertices to draw and the objects under it
    /* 0x10 */ Struct_80009A94<int> unk10;
    /* 0x20 */ Struct_80009A94<Struct_801CFEFC_Tri> unk20;
    /* 0x30 */ Struct_80009A94<Struct_800A14C0_Vertex3D> unk30;
    /* 0x40 */ Struct_80009A94<Struct_80009DAC*> unk40;
    /* 0x50 */ RwCamera* unk50;
    /* 0x54 */ RpWorld* unk54;
};

// The render callback of a shadow caster's model part
void fn_801D154C(Struct_80042090* part);

#endif
