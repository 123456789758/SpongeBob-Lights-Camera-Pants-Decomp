#ifndef ENGINE_UNK_80027BDC_H
#define ENGINE_UNK_80027BDC_H

#include "engine/objects/unk_80021BB0.h"

// What a path is made from: whether it's closed (its last point joins its first)
struct Struct_80027CA4 : public Struct_80022270 {
    /* 0x60 */ bool unk60;
};

// A point on a path: where it is and its tangent, its angle and the angle's tangent, and the
// length to the next point
struct Struct_80027BDC_Point {
    /* 0x00 */ Struct_80007C74 unk0;
    /* 0x0C */ Struct_80007C74 unkC;
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
};

// A path's points (its data's chunk 0xA0007)
struct Struct_80027CA4_Chunk : public Struct_80022270_Chunk {
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_80027BDC_Point* unkC;
};

// A path (type 6): a spline through its points. A place on it is a point's index plus how far it
// is along to the next point (0 to 1).
class Struct_80027BDC : public Struct_80021F3C {
public:
    Struct_80027BDC(const Struct_80026CAC& h, int type);
    virtual ~Struct_80027BDC();
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // 0x80028BF0
    virtual unsigned int fn_vt44() { return 6; }
    // The place nearest p, searching from t (or from the nearest point if t is negative)
    // The point nearest p
    unsigned int fn_nearest(const Struct_80007C74* p) const;
    float fn_80027E94(float t, const Struct_80007C74* p);
    // The position, the direction and the angle at t
    void fn_80028298(float t, Struct_80007C74* out);
    void fn_800283C4(float t, Struct_80007C74* out);
    float fn_80028658(float t);
    // Moves t along by a distance (false if it ran off an end of an open path)
    bool fn_80028748(float distance, float* t);
    // The distance from one place to another (the shorter way round a closed path)
    float fn_80028938(float from, float to);
    // The distance to t from the start, and the place a distance from the start (-1 if past the
    // end)
    float fn_80028A7C(float t);
    float fn_80028B70(float distance);

    /* 0x70 */ bool unk70;
    /* 0x74 */ int unk74;
    /* 0x78 */ Struct_80027BDC_Point* unk78;
    // Its length
    /* 0x7C */ float unk7C;
};

#endif
