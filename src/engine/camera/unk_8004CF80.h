#ifndef ENGINE_UNK_8004CF80_H
#define ENGINE_UNK_8004CF80_H

#include "engine/camera/unk_80023FF8.h"

// The camera's base mode (unk_8004CF80.cpp). Placeholder names throughout.

// What the camera does (follows something, looks at something, ...): where the camera is and what
// it looks at, and the blend in from the last mode's. Every other mode is one of these.
class Struct_8004CF80 : public Struct_8002CE84 {
public:
    Struct_8004CF80();
    // 0x8004D7E8
    virtual ~Struct_8004CF80() {}
    // Moves it on by dt (blending in)
    virtual void fn_vt2C(float dt);
    // 0x8004D850
    // Shows or hides it
    virtual void fn_vt1C(bool show) {}
    // Gives it to a camera (starting where the camera is)
    virtual void fn_vt10(Struct_80021F3C* o);
    // Blends in from the given position and target over t
    virtual void fn_vt44(float t, float fov, float roll, const RwV3d* pos, const RwV3d* target);
    // Sets the camera's field of view
    virtual void fn_vt48();
    // Releases it
    virtual void fn_vt0C();

    // Where the camera is, and what it looks at (blended, and placed by what the camera's
    // attached to), and its roll
    Struct_80007C74 fn_8004D47C();
    Struct_80007C74 fn_8004D5FC();
    float fn_8004D77C();

    // The camera it moves
    Struct_80023FF8* fn_camera() { return static_cast<Struct_80023FF8*>(Struct_80023F8C::unk4); }

    // Whether the target jumps to where it's to be next (instead of moving there)
    /* 0x28 */ bool unk28;
    // How far it's blended in (it's done at 1), and how fast
    /* 0x2C */ float unk2C;
    /* 0x30 */ float unk30;
    // The field of view, and the one it blends from
    /* 0x34 */ float unk34;
    /* 0x38 */ float unk38;
    // The roll it blends from, and the roll
    /* 0x3C */ float unk3C;
    /* 0x40 */ float unk40;
    // Where the camera is and what it looks at, and the ones it blends from
    /* 0x44 */ Struct_80007C74 unk44;
    /* 0x50 */ Struct_80007C74 unk50;
    /* 0x5C */ Struct_80007C74 unk5C;
    /* 0x68 */ Struct_80007C74 unk68;
};

// The camera's mode
inline Struct_8004CF80* Struct_80023FF8::fn_mode() {
    return static_cast<Struct_8004CF80*>(unk34);
}

// p placed by a RenderWare matrix
inline void fn_place(Struct_80007C74* out, const Struct_80007C74& p, const RwMatrixTag* m) {
    out->x = m->pos.x + (p.x * m->right.x + p.y * m->up.x + p.z * m->at.x);
    out->y = m->pos.y + (p.x * m->right.y + p.y * m->up.y + p.z * m->at.y);
    out->z = m->pos.z + (p.x * m->right.z + p.y * m->up.z + p.z * m->at.z);
}

// v placed by a RenderWare matrix, in place
inline void fn_placeHere(Struct_80007C74* v, const RwMatrixTag* m) {
    float x = m->pos.x + (v->x * m->right.x + v->y * m->up.x + v->z * m->at.x);
    float y = m->pos.y + (v->x * m->right.y + v->y * m->up.y + v->z * m->at.y);
    float z = m->pos.z + (v->x * m->right.z + v->y * m->up.z + v->z * m->at.z);
    v->x = x;
    v->y = y;
    v->z = z;
}

// The object the camera's attached to (0 if none)
inline Struct_80021F3C* fn_parentObject(Struct_80021F3C* o) {
    Struct_8002CF54* node = o->unk3C;
    if (node != 0 && node->fn_parent() != 0) {
        return node->fn_parent()->fn_80023F9C();
    }
    return 0;
}

// Makes the camera's base mode
Struct_8004CF80* fn_8004CFFC(Struct_80023FF8* camera, Struct_80024768* data);

#endif
