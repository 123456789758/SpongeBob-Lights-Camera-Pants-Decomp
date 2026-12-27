#ifndef ENGINE_UNK_80093398_H
#define ENGINE_UNK_80093398_H

#include "engine/physics/unk_8000C478.h"

// A view's frustum: its six planes, where it's seen from, the view's axes (forward, right and up)
// and the near and far distances. Set up in unk_80091848.cpp, clipped by in unk_80093398.cpp
class Struct_80093398 {
public:
    // 0x8006160C
    virtual ~Struct_80093398() {}
    // Sets up a perspective frustum from the field of view across and up and the near and far
    // distances
    bool fn_80091A7C(float fovX, float fovY, float near, float far, const Struct_80007C74* pos,
                     const Struct_80007C74* fwd, const Struct_80007C74* right,
                     const Struct_80007C74* up);
    // Sets up a box (orthographic) frustum from the half width and height and the near and far
    // distances
    bool fn_80092254(float halfW, float halfH, float near, float far, const Struct_80007C74* pos,
                     const Struct_80007C74* fwd, const Struct_80007C74* right,
                     const Struct_80007C74* up);
    // Sets up a frustum from its planes (turned round if flip is set)
    bool fn_80092544(const Struct_80007C74* pos, const Struct_80007C74* fwd,
                     const Struct_80007C74* right, const Struct_80007C74* up,
                     Struct_8000DCDC* planes, bool flip);
    // Sets up the frustum from pos through the polygon verts (count vertices); false if the
    // polygon isn't all in front of the near plane
    bool fn_800927E0(float near, float far, const Struct_80007C74* pos, const Struct_80007C74* fwd,
                     const Struct_80007C74* right, const Struct_80007C74* up,
                     const Struct_80007C74* verts, int count);
    // The frustum seen through the polygon verts (count vertices, on plane) into out; false if
    // none of it can be seen through it
    bool fn_80093160(const Struct_80007C74* verts, int count, const Struct_8000DCDC* plane,
                     Struct_80093398* out);

    // Clips the polygon verts (count vertices) by the planes picked by mask (bit i for plane i)
    // into out; how many vertices are left (0 if it's all clipped away)
    int fn_80093398(const Struct_80007C74* verts, int count, Struct_80007C74* out,
                    unsigned int mask);

    /* 0x04 */ Struct_8000DCDC unk4[6];
    /* 0x64 */ Struct_80007C74 unk64;
    /* 0x70 */ Struct_80007C74 unk70;
    /* 0x7C */ Struct_80007C74 unk7C;
    /* 0x88 */ Struct_80007C74 unk88;
    /* 0x94 */ float unk94;
    /* 0x98 */ float unk98;
};

// Whether p (on the plane with normal n) is inside the polygon verts (count vertices), and the
// nearest point to p that is (p itself, else on the polygon's edge)
bool fn_80093480(const Struct_800059D4* p, const Struct_800059D4* verts, int count,
                 const Struct_800059D4* n, Struct_800059D4* out);

#endif
