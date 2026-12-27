// The file name is made up (the original's isn't known).
// A hash table that keeps its chains in its own entries, and the transform helpers: from a
// quaternion, looking at a point, inverting, taking out the scale and multiplying. Then the
// identity and zero transforms. The names are made up.
#include "engine/math/unk_80093884.h"
#include "engine/math/unk_80007C74.h"
#include "engine/objects/parts/unk_80039F30.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74() {}

// out = a x b
static inline void fn_cross(Struct_80007C74* out, const Struct_80007C74* a, const Struct_80007C74* b) {
    out->x = a->y * b->z - a->z * b->y;
    out->y = a->z * b->x - a->x * b->z;
    out->z = a->x * b->y - a->y * b->x;
}

// 0x80093884
Struct_80093884::Struct_80093884(unsigned int min, unsigned int (*hash)(const void* key),
                                 int (*compare)(const void* a, const void* b)) {
    if (min < 4) {
        min = 4;
    }
    unk0 = 0;
    unk4 = 0;
    unkC = 0;
    unk8 = min;
    unk10 = 0;
    unk14 = hash;
    unk18 = compare;
}

// 0x800938B4
Struct_80093884::~Struct_80093884() {
    if (unk0 != 0) {
        delete[] unk0;
    }
}

// 0x80093910
void Struct_80093884::fn_80093910() {
    if (unkC == 0) {
        return;
    }
    Struct_80093910* e = unk0;
    for (unsigned int i = unkC; i != 0; i--, e++) {
        e->unk8 = 0;
        e->unkC = 0;
    }
    unk10 = 0;
    unk4 = &unk0[unkC - 1];
}

// 0x800939BC
void* Struct_80093884::fn_800939BC(void* key, void* value, bool replace) {
    if (unk10 >= unkC * 3 / 4) {
        fn_80093C48(1);
    }
    Struct_80093910* home;
    Struct_80093910* e;
    unsigned int i = unk14(key) & (unkC - 1);
    home = e = &unk0[i];
    for (; e != 0 && (e->unk8 & 1); e = e->unkC) {
        if (unk18(key, e->unk0) == 0) {
            if (replace) {
                void* old = e->unk4;
                e->unk4 = value;
                return old;
            }
            return value;
        }
    }
    if (home != e) {
        // Its home entry is in use: chain a free entry after it if it holds the same chain,
        // else move what it holds out to the free entry
        unsigned int j = unk14(home->unk0) & (unkC - 1);
        if (j == i) {
            unk4->unkC = home->unkC;
            home->unkC = unk4;
            home = unk4;
        } else {
            Struct_80093910* prev = &unk0[j];
            while (prev->unkC != home) {
                prev = prev->unkC;
            }
            prev->unkC = unk4;
            *unk4 = *home;
            home->unkC = 0;
        }
    }
    home->unk0 = key;
    home->unk4 = value;
    home->unk8 |= 1;
    unk10++;
    // On to the next free entry
    while (unk4->unk8 & 1) {
        if (unk4 == unk0) {
            unk4 = &unk0[unkC - 1];
        } else {
            unk4--;
        }
    }
    return 0;
}

// 0x80093B94
void* Struct_80093884::fn_80093B94(const void* key) {
    if (unkC != 0) {
        unsigned int i = unk14(key) & (unkC - 1);
        for (Struct_80093910* e = &unk0[i]; e != 0 && (e->unk8 & 1); e = e->unkC) {
            if (unk18(key, e->unk0) == 0) {
                return e->unk4;
            }
        }
    }
    return 0;
}

// 0x80093C48
bool Struct_80093884::fn_80093C48(int grow) {
    unsigned int count = unkC;
    unsigned int n;
    if (grow) {
        n = unkC << 1;
        if (n < unk8) {
            n = unk8;
        }
    } else {
        n = unkC >> 1;
        if (n <= unk8) {
            return false;
        }
    }
    Struct_80093910* old = unk0;
    Struct_80093910* e = old;
    unk0 = new Struct_80093910[n];
    unkC = n;
    Struct_80093910* fresh = unk0;
    for (unsigned int i = n; i != 0; i--, fresh++) {
        fresh->unk0 = 0;
        fresh->unk4 = 0;
        fresh->unk8 = 0;
        fresh->unkC = 0;
    }
    unk4 = &unk0[unkC - 1];
    unk10 = 0;
    // Everything back in
    while (count-- != 0) {
        if (e->unk8 & 1) {
            fn_800939BC(e->unk0, e->unk4, false);
        }
        e++;
    }
    if (old != 0) {
        delete[] old;
    }
    return true;
}

// 0x80093DFC
extern "C" void fn_80093DFC(RwMatrixTag* m, const RtQuat* q) {
    float x2 = 2.0f * q->imag.x;
    float y2 = 2.0f * q->imag.y;
    float z2 = 2.0f * q->imag.z;
    float xw = x2 * q->real;
    float yw = y2 * q->real;
    float zw = z2 * q->real;
    float xx = x2 * q->imag.x;
    float xy = y2 * q->imag.x;
    float xz = z2 * q->imag.x;
    float yy = y2 * q->imag.y;
    float yz = z2 * q->imag.y;
    float zz = z2 * q->imag.z;
    m->right.x = 1.0f - (yy + zz);
    m->up.x = xy - zw;
    m->at.x = xz + yw;
    m->right.y = xy + zw;
    m->up.y = 1.0f - (xx + zz);
    m->at.y = yz - xw;
    m->right.z = xz - yw;
    m->up.z = yz + xw;
    m->at.z = 1.0f - (xx + yy);
    m->pos.z = 0.0f;
    m->pos.y = 0.0f;
    m->pos.x = 0.0f;
}

// 0x80093ED4
void fn_80093ED4(RwMatrixTag* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up) {
    Struct_80007C74 at = *target - *eye;
    fn_normalize(at);
    Struct_80007C74 right;
    fn_cross(&right, &at, up);
    fn_normalize(right);
    m->up.x = at.x;
    m->up.y = at.y;
    m->up.z = at.z;
    m->right.x = right.x;
    m->right.y = right.y;
    m->right.z = right.z;
    m->at.x = right.y * at.z - right.z * at.y;
    m->at.y = right.z * at.x - right.x * at.z;
    m->at.z = right.x * at.y - right.y * at.x;
    m->pos.x = eye->x;
    m->pos.y = eye->y;
    m->pos.z = eye->z;
}

// 0x800941A4
void fn_800941A4(Struct_80007BC8* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up) {
    Struct_80007C74 at = *target - *eye;
    fn_normalize(at);
    Struct_80007C74 right;
    fn_cross(&right, &at, up);
    fn_normalize(right);
    m->unk10.x = right.y * at.z - right.z * at.y;
    m->unk10.y = right.z * at.x - right.x * at.z;
    m->unk10.z = right.x * at.y - right.y * at.x;
    m->unk0.x = -right.x;
    m->unk0.y = -right.y;
    m->unk0.z = -right.z;
    m->unk20.x = at.x;
    m->unk20.y = at.y;
    m->unk20.z = at.z;
    m->unk30.x = eye->x;
    m->unk30.y = eye->y;
    m->unk30.z = eye->z;
}

// 0x80094480
void fn_80094480(RwMatrixTag* m, const Struct_80007C74* eye, const Struct_80007C74* target,
                 const Struct_80007C74* up, int axisA, int axisB) {
    Struct_80031DC8_Matrix look;
    look.flags = 0;
    // The axes picked by number (0-2, or 3-5 for the opposite ways)
    Struct_80007C74 a;
    Struct_80007C74 b;
    a.x = a.y = a.z = 0.0f;
    b.x = b.y = b.z = 0.0f;
    if (axisA > 2) {
        a[axisA - 3] = -1.0f;
    } else {
        a[axisA] = 1.0f;
    }
    if (axisB > 2) {
        b[axisB - 3] = -1.0f;
    } else {
        b[axisB] = 1.0f;
    }
    Struct_80007C74 right;
    fn_cross(&right, &a, &b);
    m->up.x = a.x;
    m->up.y = a.y;
    m->up.z = a.z;
    m->right.x = right.x;
    m->right.y = right.y;
    m->right.z = right.z;
    m->at.x = b.x;
    m->at.y = b.y;
    m->at.z = b.z;
    m->pos.x = 0.0f;
    m->pos.y = 0.0f;
    m->pos.z = 0.0f;
    fn_80093ED4(&look, eye, target, up);
    fn_800951F8(m, &look);
}

// 0x800945B8
void fn_800945B8(RwMatrixTag* m, const RtQuat* q) {
    Struct_80031DC8_Matrix rot;
    rot.flags = 0;
    fn_80093DFC(&rot, q);
    fn_800951F8(m, &rot);
}

// 0x800946A0
void fn_800946A0(RwMatrixTag* m, const RtQuat* q) {
    Struct_80031DC8_Matrix rot;
    rot.flags = 0;
    fn_80093DFC(&rot, q);
    fn_800953D0(m, &rot);
}

// 0x80094788
void fn_80094788(Struct_80007BC8* m) {
    // The axes are at right angles: the turn's inverse is its transpose
    float t = m->unk0.y;
    m->unk0.y = m->unk10.x;
    m->unk10.x = t;
    t = m->unk0.z;
    m->unk0.z = m->unk20.x;
    m->unk20.x = t;
    t = m->unk10.z;
    m->unk10.z = m->unk20.y;
    m->unk20.y = t;
    m->unk30.x = -m->unk30.x;
    m->unk30.y = -m->unk30.y;
    m->unk30.z = -m->unk30.z;
    float x = m->unk0.x * m->unk30.x + m->unk10.x * m->unk30.y + m->unk20.x * m->unk30.z;
    float y = m->unk0.y * m->unk30.x + m->unk10.y * m->unk30.y + m->unk20.y * m->unk30.z;
    float z = m->unk0.z * m->unk30.x + m->unk10.z * m->unk30.y + m->unk20.z * m->unk30.z;
    m->unk30.x = x;
    m->unk30.y = y;
    m->unk30.z = z;
}

// 0x80094840
void fn_80094840(RwMatrixTag* m) {
    Struct_80031DC8_Matrix copy = *m;
    fn_800948F4((Struct_80007BC8*)m, (Struct_80007BC8*)&copy);
}

// 0x800948F4
void fn_800948F4(Struct_80007BC8* out, const Struct_80007BC8* in) {
    // The 2x2 determinants of the y and z columns: of the axes, and of each with the position
    float c0a = in->unk10.y * in->unk20.z;
    float c0b = in->unk20.y * in->unk10.z;
    float c0 = c0a - c0b;
    float c1a = in->unk0.y * in->unk20.z;
    float c1b = in->unk20.y * in->unk0.z;
    float c1 = c1a - c1b;
    float c2a = in->unk0.y * in->unk10.z;
    float c2b = in->unk10.y * in->unk0.z;
    float c2 = c2a - c2b;
    float d0a = in->unk10.y * in->unk30.z;
    float d0b = in->unk30.y * in->unk10.z;
    float d0 = d0a - d0b;
    float d1a = in->unk0.y * in->unk30.z;
    float d1b = in->unk30.y * in->unk0.z;
    float d1 = d1a - d1b;
    float d2a = in->unk20.y * in->unk30.z;
    float d2b = in->unk30.y * in->unk20.z;
    float d2 = d2a - d2b;
    float inv = 1.0f / (in->unk0.x * c0 - in->unk10.x * c1 + in->unk20.x * c2);
    out->unk0.x = c0 * inv;
    out->unk0.y = -c1 * inv;
    out->unk0.z = c2 * inv;
    out->unk10.x = inv * -(in->unk10.x * in->unk20.z - in->unk20.x * in->unk10.z);
    out->unk10.y = inv * (in->unk0.x * in->unk20.z - in->unk20.x * in->unk0.z);
    out->unk10.z = inv * -(in->unk0.x * in->unk10.z - in->unk10.x * in->unk0.z);
    out->unk20.y = inv * -(in->unk0.x * in->unk20.y - in->unk20.x * in->unk0.y);
    out->unk20.z = inv * (in->unk0.x * in->unk10.y - in->unk10.x * in->unk0.y);
    out->unk20.x = inv * (in->unk10.x * in->unk20.y - in->unk20.x * in->unk10.y);
    out->unk30.x = inv * -(in->unk10.x * d2 - in->unk20.x * d0 + in->unk30.x * c0);
    out->unk30.y = inv * (in->unk0.x * d2 - in->unk20.x * d1 + in->unk30.x * c1);
    out->unk30.z = inv * -(in->unk0.x * d0 - in->unk10.x * d1 + in->unk30.x * c2);
}

// 0x80094AF4
void fn_80094AF4(Struct_80007BC8* out, const Struct_80007BC8* a, const Struct_80007BC8* b) {
    Struct_80007BC8 inv;
    inv.unkC = 0;
    fn_800948F4(&inv, a);
    fn_80095608(out, b, &inv);
}

// 0x80094B58
void fn_80094B58(Struct_80007BC8* m, Struct_80007C74* scale) {
    Struct_80007C74 right(m->unk0.x, m->unk0.y, m->unk0.z);
    Struct_80007C74 up(m->unk10.x, m->unk10.y, m->unk10.z);
    Struct_80007C74 at(m->unk20.x, m->unk20.y, m->unk20.z);
    float sx = fn_normalize(right);
    float sy = fn_normalize(up);
    float sz = fn_normalize(at);
    if (scale != 0) {
        scale->x = sx;
        scale->y = sy;
        scale->z = sz;
    }
    m->unk0.x = right.x;
    m->unk0.y = right.y;
    m->unk0.z = right.z;
    m->unk10.x = up.x;
    m->unk10.y = up.y;
    m->unk10.z = up.z;
    m->unk20.x = at.x;
    m->unk20.y = at.y;
    m->unk20.z = at.z;
}

// 0x80094F10
void fn_80094F10(const RwMatrixTag* m, Struct_80007C74* scale) {
    Struct_80007C74 right(m->right.x, m->right.y, m->right.z);
    Struct_80007C74 up(m->up.x, m->up.y, m->up.z);
    Struct_80007C74 at(m->at.x, m->at.y, m->at.z);
    scale->x = fn_length(right);
    scale->y = fn_length(up);
    scale->z = fn_length(at);
}

// 0x800951F8
void fn_800951F8(RwMatrixTag* m, const RwMatrixTag* b) {
    RwMatrixTag r;
    r.right.x = b->right.x * m->right.x + b->up.x * m->right.y + b->at.x * m->right.z;
    r.up.x = b->right.x * m->up.x + b->up.x * m->up.y + b->at.x * m->up.z;
    r.at.x = b->right.x * m->at.x + b->up.x * m->at.y + b->at.x * m->at.z;
    r.pos.x = b->right.x * m->pos.x + b->up.x * m->pos.y + b->at.x * m->pos.z + b->pos.x;
    r.right.y = b->right.y * m->right.x + b->up.y * m->right.y + b->at.y * m->right.z;
    r.up.y = b->right.y * m->up.x + b->up.y * m->up.y + b->at.y * m->up.z;
    r.at.y = b->right.y * m->at.x + b->up.y * m->at.y + b->at.y * m->at.z;
    r.pos.y = b->right.y * m->pos.x + b->up.y * m->pos.y + b->at.y * m->pos.z + b->pos.y;
    r.right.z = b->right.z * m->right.x + b->up.z * m->right.y + b->at.z * m->right.z;
    r.up.z = b->right.z * m->up.x + b->up.z * m->up.y + b->at.z * m->up.z;
    r.at.z = b->right.z * m->at.x + b->up.z * m->at.y + b->at.z * m->at.z;
    r.pos.z = b->right.z * m->pos.x + b->up.z * m->pos.y + b->at.z * m->pos.z + b->pos.z;
    m->right.x = r.right.x;
    m->up.x = r.up.x;
    m->at.x = r.at.x;
    m->pos.x = r.pos.x;
    m->right.y = r.right.y;
    m->up.y = r.up.y;
    m->at.y = r.at.y;
    m->pos.y = r.pos.y;
    m->right.z = r.right.z;
    m->up.z = r.up.z;
    m->at.z = r.at.z;
    m->pos.z = r.pos.z;
}

// 0x800953D0
void fn_800953D0(RwMatrixTag* m, const RwMatrixTag* b) {
    RwMatrixTag r;
    r.right.x = m->right.x * b->right.x + m->up.x * b->right.y + m->at.x * b->right.z;
    r.up.x = m->right.x * b->up.x + m->up.x * b->up.y + m->at.x * b->up.z;
    r.at.x = m->right.x * b->at.x + m->up.x * b->at.y + m->at.x * b->at.z;
    r.pos.x = m->right.x * b->pos.x + m->up.x * b->pos.y + m->at.x * b->pos.z + m->pos.x;
    r.right.y = m->right.y * b->right.x + m->up.y * b->right.y + m->at.y * b->right.z;
    r.up.y = m->right.y * b->up.x + m->up.y * b->up.y + m->at.y * b->up.z;
    r.at.y = m->right.y * b->at.x + m->up.y * b->at.y + m->at.y * b->at.z;
    r.pos.y = m->right.y * b->pos.x + m->up.y * b->pos.y + m->at.y * b->pos.z + m->pos.y;
    r.right.z = m->right.z * b->right.x + m->up.z * b->right.y + m->at.z * b->right.z;
    r.up.z = m->right.z * b->up.x + m->up.z * b->up.y + m->at.z * b->up.z;
    r.at.z = m->right.z * b->at.x + m->up.z * b->at.y + m->at.z * b->at.z;
    r.pos.z = m->right.z * b->pos.x + m->up.z * b->pos.y + m->at.z * b->pos.z + m->pos.z;
    m->right.x = r.right.x;
    m->up.x = r.up.x;
    m->at.x = r.at.x;
    m->pos.x = r.pos.x;
    m->right.y = r.right.y;
    m->up.y = r.up.y;
    m->at.y = r.at.y;
    m->pos.y = r.pos.y;
    m->right.z = r.right.z;
    m->up.z = r.up.z;
    m->at.z = r.at.z;
    m->pos.z = r.pos.z;
}

// 0x80095608
void fn_80095608(Struct_80007BC8* out, const Struct_80007BC8* a, const Struct_80007BC8* b) {
    out->unk0.x = a->unk0.x * b->unk0.x + a->unk10.x * b->unk0.y + a->unk20.x * b->unk0.z;
    out->unk10.x = a->unk0.x * b->unk10.x + a->unk10.x * b->unk10.y + a->unk20.x * b->unk10.z;
    out->unk20.x = a->unk0.x * b->unk20.x + a->unk10.x * b->unk20.y + a->unk20.x * b->unk20.z;
    out->unk30.x = a->unk0.x * b->unk30.x + a->unk10.x * b->unk30.y + a->unk20.x * b->unk30.z + a->unk30.x;
    out->unk0.y = a->unk0.y * b->unk0.x + a->unk10.y * b->unk0.y + a->unk20.y * b->unk0.z;
    out->unk10.y = a->unk0.y * b->unk10.x + a->unk10.y * b->unk10.y + a->unk20.y * b->unk10.z;
    out->unk20.y = a->unk0.y * b->unk20.x + a->unk10.y * b->unk20.y + a->unk20.y * b->unk20.z;
    out->unk30.y = a->unk0.y * b->unk30.x + a->unk10.y * b->unk30.y + a->unk20.y * b->unk30.z + a->unk30.y;
    out->unk0.z = a->unk0.z * b->unk0.x + a->unk10.z * b->unk0.y + a->unk20.z * b->unk0.z;
    out->unk10.z = a->unk0.z * b->unk10.x + a->unk10.z * b->unk10.y + a->unk20.z * b->unk10.z;
    out->unk20.z = a->unk0.z * b->unk20.x + a->unk10.z * b->unk20.y + a->unk20.z * b->unk20.z;
    out->unk30.z = a->unk0.z * b->unk30.x + a->unk10.z * b->unk30.y + a->unk20.z * b->unk30.z + a->unk30.z;
}

Struct_80031DC8_Matrix lbl_804BFEA0 = Struct_80031DC8_Matrix(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f,
                                                             0.0f, 1.0f, 0.0f);
Struct_80031DC8_Matrix lbl_804BFEE0 = Struct_80031DC8_Matrix(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                                             0.0f, 0.0f, 0.0f);
