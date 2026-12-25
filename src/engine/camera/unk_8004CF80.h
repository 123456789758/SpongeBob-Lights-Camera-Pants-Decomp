#ifndef ENGINE_UNK_8004CF80_H
#define ENGINE_UNK_8004CF80_H

#include "engine/camera/unk_80023FF8.h"

// The camera's base mode (unk_8004CF80.cpp). Placeholder names throughout.

// What the camera does (follows something, looks at something, ...): where the camera is and what
// it looks at, and the blend in from the last mode's. Every other mode is one of these.
class Struct_8004CF80 : public Struct_8002CE84 {
public:
    Struct_8004CF80();
    virtual ~Struct_8004CF80() {}
    // Moves it on by dt (blending in)
    virtual void fn_vt2C(float dt);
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
    RwV3d fn_8004D5FC();
    float fn_8004D77C();

    // The camera it moves
    Struct_80023FF8* fn_camera() { return static_cast<Struct_80023FF8*>(Struct_80023F8C::unk4); }

    // Whether the target jumps to where it's to be next (instead of moving there)
    bool unk28;
    // How far it's blended in (it's done at 1), and how fast
    float unk2C;
    float unk30;
    // The field of view, and the one it blends from
    float unk34;
    float unk38;
    // The roll it blends from, and the roll
    float unk3C;
    float unk40;
    // Where the camera is and what it looks at, and the ones it blends from
    Struct_80007C74 unk44;
    Struct_80007C74 unk50;
    Struct_80007C74 unk5C;
    Struct_80007C74 unk68;
};

// The camera's mode
inline Struct_8004CF80* Struct_80023FF8::fn_mode() {
    return static_cast<Struct_8004CF80*>(unk34);
}

// p placed by a RenderWare matrix
inline void fn_place(Struct_80007C74* out, const Struct_80007C74& p, const RwMatrix* m) {
    out->x = m->unk30.x + (p.x * m->unk0.x + p.y * m->unk10.x + p.z * m->unk20.x);
    out->y = m->unk30.y + (p.x * m->unk0.y + p.y * m->unk10.y + p.z * m->unk20.y);
    out->z = m->unk30.z + (p.x * m->unk0.z + p.y * m->unk10.z + p.z * m->unk20.z);
}

// v placed by a RenderWare matrix, in place
inline void fn_placeHere(Struct_80007C74* v, const RwMatrix* m) {
    float x = m->unk30.x + (v->x * m->unk0.x + v->y * m->unk10.x + v->z * m->unk20.x);
    float y = m->unk30.y + (v->x * m->unk0.y + v->y * m->unk10.y + v->z * m->unk20.y);
    float z = m->unk30.z + (v->x * m->unk0.z + v->y * m->unk10.z + v->z * m->unk20.z);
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
