// The file name is made up (the original's isn't known).
// The rest of the collidable object's base class (parenting, the lists it keeps, its do-nothing
// tests), and the box: a collidable tested as its own box (unk_80009DAC.h). The names are made up.
// .sdata2 also gets <math.h>'s unused weak sqrtf constants.
#include <cstring>
#include "engine/physics/unk_80013D40.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/physics/unk_8000A5E0.h"
#include "engine/physics/unk_8000BE94.h"

bool fn_80005910(const float* point, const float* center, const float* extent, float radius);
bool fn_80007518(const Struct_80007C74* center, const Struct_80007C74* extent,
                 const Struct_80007C74* p0, const Struct_80007C74* p1);
bool fn_80007C78(const Struct_80007C78* a, const Struct_80007C78* b);

// How many links follow list head
static inline int fn_count(Struct_80008A8C* head) {
    int n = 0;
    for (Struct_80008A8C* l = head->unk0; l != head; l = l->unk0) {
        n++;
    }
    return n;
}

// 0x8000A0B4
Struct_8000A0B4* Struct_80009DAC::fn_8000A0B4() {
    if (unk4C != 0 && unk98 == unk4C->unk11C) {
        return unk94;
    }
    return 0;
}

// 0x8000A0E0
void Struct_80009DAC::fn_8000A0E0(Struct_80009DAC* p, short idx, const Struct_80007C74* offset) {
    fn_setParent(p);
    unk92 = idx;
    if (offset != 0) {
        unk7C = *offset;
    }
}

// 0x8000A16C
bool Struct_80009DAC::fn_8000A16C(Struct_80009DAC* o) {
    return o->unk78 == this;
}

// 0x8000A180
bool Struct_80009DAC::fn_8000A180(Struct_80009DAC* o, bool add) {
    int i;
    if (add == true) {
        if (unk88 == 0) {
            unk88 = (Struct_80009DAC**)fn_800959F4(6 * sizeof(Struct_80009DAC*), 0);
            memset(unk88, 0, 6 * sizeof(Struct_80009DAC*));
        }
        for (i = 0; i < 6; i++) {
            if (unk88[i] == 0) {
                unk88[i] = o;
                return true;
            }
        }
    } else if (unk88 != 0) {
        for (i = 0; i < 6; i++) {
            if (unk88[i] == o) {
                unk88[i] = 0;
                return true;
            }
        }
    }
    return false;
}

// 0x8000A278
void Struct_80009DAC::fn_8000A278() {
    if (unk88 != 0) {
        fn_80095A24(unk88);
        unk88 = 0;
    }
}

// 0x8000A2B8
void Struct_80009DAC::fn_8000A2B8() {}

// 0x8000A2BC
void Struct_80009DAC::fn_8000A2BC(const Struct_80007C74* p) {
    unk30 = *p;
}

// 0x8000A2D8
void Struct_80009DAC::fn_8000A2D8() {
    int i;
    for (i = 0; i < unk8C; i++) {
        unk64[i]->fn_8000C29C(this);
    }
    unk8C = 0;
    while (fn_count(&unk70) != 0) {
        Struct_80009DAC* o = static_cast<Struct_80009DAC*>(unk70.unk0);
        o->fn_setParent(0);
        o->unk92 = -1;
    }
    fn_setParent(0);
    unk92 = -1;
}

// 0x8000A458
void Struct_80009DAC::fn_8000A458(Struct_8000BE94* t) {
    if (unk8C + 1 > unk8E) {
        unk8E += 3;
        Struct_8000BE94** a = (Struct_8000BE94**)fn_800959F4(unk8E * sizeof(Struct_8000BE94*), 0);
        if (unk64 != 0) {
            memcpy(a, unk64, unk8C * sizeof(Struct_8000BE94*));
            fn_80095A24(unk64);
        }
        unk64 = a;
    }
    unk64[unk8C++] = t;
}

// 0x8000A500
void Struct_80009DAC::fn_8000A500(Struct_8000BE94* t) {
    for (int i = 0; i < unk8C; i++) {
        if (unk64[i] == t) {
            unk8C--;
            if (i < unk8C) {
                unk64[i] = unk64[unk8C];
            }
        }
    }
}

// 0x8000A55C
void Struct_80009DAC::fn_8000A55C(Struct_8000A0B4* p) {
    if (unk4C != 0) {
        if (unk98 != unk4C->unk11C) {
            unk94 = 0;
            unk98 = unk4C->unk11C;
        }
        p->unk2C = unk94;
        unk94 = p;
    }
}

// 0x8000A59C
bool Struct_80009DAC::fn_8000A59C(const Struct_80007C74*, const Struct_80007C74*, void*) {
    return false;
}

// 0x8000A5A4
bool Struct_80009DAC::fn_8000A5A4(float*, void*, float) {
    return false;
}

// 0x8000A5AC
bool Struct_80009DAC::fn_8000A5AC(const Struct_80007C74*, const Struct_80007C74*, void*) {
    return false;
}

// 0x8000A5B4
bool Struct_80009DAC::fn_8000A5B4(const Struct_80007C78*, void*) {
    return false;
}

// 0x8000A5BC
bool Struct_80009DAC::fn_8000A5BC(const Struct_80007C74*, const Struct_80007C74*,
                                  Struct_8000A870*) {
    return false;
}

// 0x8000A5C4
bool Struct_80009DAC::fn_8000A5C4(const Struct_80007C74*, const Struct_80007C74*,
                                  Struct_8000A870*, float) {
    return false;
}

// 0x8000A5CC
bool Struct_80009DAC::fn_8000A5CC(const Struct_80007C74*, const Struct_80007C74*,
                                  const Struct_80007C74*, Struct_8000A870*) {
    return false;
}

// 0x8000A5D4
bool Struct_80009DAC::fn_8000A5D4(int, Struct_8000DBA0*) const {
    return false;
}

// 0x8000A5DC
void Struct_80009DAC::fn_8000A5DC(void*) {}

// 0x8000A5E0
Struct_8000A5E0::Struct_8000A5E0() {
    unk48 = 1;
}

// 0x8000A624
Struct_8000A5E0::~Struct_8000A5E0() {}

// 0x8000A684
bool Struct_8000A5E0::fn_8000A684(const Struct_80007C74* extent) {
    if (unk4C == 0) {
        unk3C = *extent;
        return true;
    }
    return false;
}

// 0x8000A6B8
bool Struct_8000A5E0::fn_8000A59C(const Struct_80007C74* p0, const Struct_80007C74* p1, void*) {
    return fn_80007518(&unk30, &unk3C, p0, p1);
}

// 0x8000A6EC
bool Struct_8000A5E0::fn_8000A5A4(float* point, void*, float radius) {
    return fn_80005910(point, &unk30.x, &unk3C.x, radius);
}

// 0x8000A71C
bool Struct_8000A5E0::fn_8000A5AC(const Struct_80007C74* center, const Struct_80007C74* extent,
                                  void*) {
    if (fabsf(unk30.x - center->x) > extent->x + unk3C.x) {
        return false;
    }
    if (fabsf(unk30.y - center->y) > extent->y + unk3C.y) {
        return false;
    }
    return fabsf(unk30.z - center->z) > extent->z + unk3C.z ? false : true;
}

// 0x8000A7B4
bool Struct_8000A5E0::fn_8000A5B4(const Struct_80007C78* box, void*) {
    Struct_80007C78 b;
    b.unk30.x = unk30.x;
    b.unk30.y = unk30.y;
    b.unk30.z = unk30.z;
    b.unk0[0].x = 1.0f;
    b.unk0[0].y = 0.0f;
    b.unk0[0].z = 0.0f;
    b.unk0[1].x = 0.0f;
    b.unk0[1].y = 1.0f;
    b.unk0[1].z = 0.0f;
    b.unk0[2].x = 0.0f;
    b.unk0[2].y = 0.0f;
    b.unk0[2].z = 1.0f;
    b.unk24.x = unk3C.x;
    b.unk24.y = unk3C.y;
    b.unk24.z = unk3C.z;
    return fn_80007C78(&b, box);
}
