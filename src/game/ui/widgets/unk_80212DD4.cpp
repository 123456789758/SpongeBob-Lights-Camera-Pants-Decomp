// The file name is made up (the original's isn't known).
// A widget that shows a game object's model on a screen: every frame it steps the model, places the
// object where the widget is (scaled, rotated and offset) and draws it. The names are made up.
// NON-MATCHING: 2 functions
#include "game/ui/widgets/unk_80212DD4.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/objects/parts/unk_80042014.h"
#include <math.h>
#include <new>

inline Struct_80007C74::Struct_80007C74() {}

// 0x80212DD4
// Makes the widget
Struct_80212DD4::Struct_80212DD4(const Struct_8009A2A8& name) : Struct_801E8300(name) {
    unk78.x = unk78.y = unk78.z = 0.0f;
    unk84.x = unk84.y = unk84.z = 0.0f;
    unk90.x = unk90.y = unk90.z = 0.0f;
}

// 0x80212E40
// Destroys it
Struct_80212DD4::~Struct_80212DD4() {
}

// 0x80212EA0
// Sets it up
bool Struct_80212DD4::fn_vt10() {
    if (unk70) {
        return true;
    }
    return Struct_801E8300::fn_vt10();
}

// 0x80212ED4
// Steps the model (if it's a skinned or an animated one) and spins it
bool Struct_80212DD4::fn_vt14(float dt) {
    // NON-MATCHING: first draft
    if (!unk6C) {
        Struct_80021F3C* o = fn_getObject(unk74);
        if (o != 0) {
            Struct_80042090* model = o->unk38;
            if (model != 0) {
                int kind = model->fn_vt40();
                if (kind == 4 || kind == 3) {
                    model->unk2C_80 = 1;
                    model->fn_vt2C(dt);
                    model->unk2C_80 = 0;
                }
            }
        }
    }
    unk84.x += unk90.x * dt;
    unk84.y += unk90.y * dt;
    unk84.z += unk90.z * dt;
    return Struct_801E8300::fn_vt14(dt);
}

// Whether x is far enough from 0 to count
static inline bool fn_isSet(const float& x) {
    return fabsf(x) > 1e-6f;
}

// 0x80213004
// Puts the object where the widget is, and draws its model
bool Struct_80212DD4::fn_vt18(RwMatrix* m, unsigned int depth) {
    // NON-MATCHING: first draft
    if (unk74.unk0 == 0) {
        return false;
    }
    Struct_80021F3C* o = fn_getObject(unk74);
    if (o == 0) {
        unk74.unk0 = 0;
        return false;
    }
    if (fn_vt48() && unk8->unk6C) {
        return Struct_801E8300::fn_vt18(m, 0);
    }
    if (!unk6C && unk6D) {
        Struct_80042090* model = o->unk38;
        if (model != 0) {
            Struct_80031DC8_Matrix mat = *m;
            fn_moveBy(mat, unk2C, unk30, 0.0f);
            if (depth != 0) {
                fn_setVector(mat.unk30, mat.unk30.x, mat.unk30.y,
                             mat.unk30.z + 0.5f * depth);
            }
            fn_scaleBy(mat, unk48, -unk4C, -unk48);
            if (fabsf(unk3C) > 1e-6f) {
                fn_turnZ(mat, unk3C);
            }
            if (fn_isSet(unk84.x)) {
                fn_turnX(mat, unk84.x);
            }
            if (fn_isSet(unk84.y)) {
                fn_turnY(mat, unk84.y);
            }
            if (fn_isSet(unk84.z)) {
                fn_turnZ(mat, unk84.z);
            }
            if (unk78.fn_lengthSq() > 1e-6f) {
                fn_moveBy(mat, unk78.x, unk78.y, unk78.z);
            }
            mat.unkC &= ~0x20000;
            RwFrameTransform(o->unk6C, &mat, 0);
            model->unk2C_80 = 1;
            model->fn_vt44();
            model->unk2C_80 = 0;
        }
    }
    return Struct_801E8300::fn_vt18(m, 0);
}

// 0x80213624
// Releases the widget
bool Struct_80212DD4::fn_vt1C() {
    unk74.unk0 = 0;
    return Struct_801E8300::fn_vt1C();
}

// 0x8021364C
// Copies the widget onto another of its type
bool Struct_80212DD4::fn_vt20(Struct_801E8300* dst) {
    if (Struct_801E8300::fn_vt20(dst)) {
        if (dst != 0 && dst->fn_vt2C() == 3) {
            Struct_80212DD4* w = static_cast<Struct_80212DD4*>(dst);
            if (w != 0) {
                w->fn_8021370C(unk74);
                w->fn_8021376C(unk78.x, unk78.y, unk78.z);
                w->fn_8021377C(unk84.x, unk84.y, unk84.z);
                w->fn_8021378C(unk90.x, unk90.y, unk90.z);
                return true;
            }
        }
    }
    return false;
}

// 0x8021370C
// Sets the object shown (and stops it being drawn where it is)
void Struct_80212DD4::fn_8021370C(const Struct_80026CAC& h) {
    unk74 = h;
    Struct_80021F3C* o = fn_getObject(unk74);
    if (o != 0 && o->unk38 != 0) {
        o->unk38->unk2C_80 = 0;
    }
}

// 0x8021376C
// Sets the offset
void Struct_80212DD4::fn_8021376C(float x, float y, float z) {
    unk78.x = x;
    unk78.y = y;
    unk78.z = z;
}

// 0x8021377C
// Sets the rotation
void Struct_80212DD4::fn_8021377C(float x, float y, float z) {
    unk84.x = x;
    unk84.y = y;
    unk84.z = z;
}

// 0x8021378C
// Sets the spin
void Struct_80212DD4::fn_8021378C(float x, float y, float z) {
    unk90.x = x;
    unk90.y = y;
    unk90.z = z;
}

// 0x8021379C
// Its type
int Struct_80212DD4::fn_vt2C() {
    return 3;
}
