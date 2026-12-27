// The file name is made up (the original's isn't known).
// Releasing the shared animations (unk_8001BDBC.cpp), and the animation blender: a list of
// animations, each on its own interpolator, blended by weight into a hierarchy, with the root's
// translation kept, cleared or eased back in. The names are made up.
#include "engine/animation/unk_8001BE4C.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/physics/unk_80007BC8.h"

// The vector's default constructor does nothing
inline Struct_80007C74::Struct_80007C74() {}

// 0x8001BE4C
void fn_8001BE4C(Struct_8001BDBC* p) {
    if (--p->unk40 == 0) {
        p->~Struct_8001BDBC();
        fn_80095A24(p);
    }
}

// 0x8001BECC
void Struct_8001BECC::fn_8001BECC() {
    if (unk0 != 0) {
        for (unsigned int i = 0; i < unk4; i++) {
            (&unk0[i])->~Struct_8001BECC_Entry();
        }
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = 0;
    unk4 = 0;
}

// 0x8001BF64
Struct_8001BF64::Struct_8001BF64() {
    unk2C = 0;
    unk20.x = unk20.y = unk20.z = 0.0f;
    unk40 = 0.0f;
    unk14.x = unk14.y = unk14.z = 0.0f;
    unk8 = 0;
    unk44 = 0;
}

// 0x8001BFB0
Struct_8001BF64::~Struct_8001BF64() {
    fn_8001C704();
    if (unk8 != 0) {
        fn_80095A24(unk8);
    }
}

// 0x8001C01C
void Struct_8001BF64::fn_8001C01C(RpHAnimHierarchy* h, RpSkin* skin, bool modelling) {
    unk4 = h;
    RtAnimInterpolatorSetKeyFrameCallBacks(unk4->unk20, 1);
    unsigned int flags = unk4->unk0 & ~0x7000;
    unk4->unk0 = modelling ? flags | 0x1000 : flags | 0x4000;
    if (modelling) {
        fn_8032C154(unk4);
    }
    if (skin != 0) {
        unk8 = (Struct_80007BC8*)fn_800959F4(h->unk4 * sizeof(Struct_80007BC8), 0);
        Struct_80007BC8* m = unk8;
        for (int i = 0; i < h->unk4; i++) {
            const Struct_80007BC8* bone = &RpSkinGetSkinToBoneMatrices(skin)[i];
            RwMatrixInvert(&m[i], bone);
        }
    }
}

// What an event callback needs: the blender and the animation
struct Struct_8001C0EC {
    /* 0x00 */ Struct_8001BF64* unk0;
    /* 0x04 */ Struct_8001E37C* unk4;
};

// 0x8001C0EC
void fn_8001C0EC(const char* event, void* data) {
    Struct_8001C0EC* d = (Struct_8001C0EC*)data;
    d->unk0->fn_8001C9CC(d->unk4, event);
}

// 0x8001C124
bool Struct_8001BF64::fn_8001C124(float dt) {
    Struct_8001C0EC data;
    data.unk0 = this;
    Struct_80049D3C_Iter<Struct_8001E37C> it(&unkC);
    while (it.fn_valid()) {
        Struct_8001E37C* a = *it;
        ++it;
        if (!a->fn_8001E4B8(dt)) {
            fn_8001C6A0(a);
        } else {
            data.unk4 = a;
            a->fn_8001E9E8(fn_8001C0EC, &data);
        }
    }
    return true;
}

// Whether there's nothing in the list
static inline bool fn_isEmpty(Struct_80008A8C* list) {
    return list->unk0 == list;
}

// The weights so far
struct Struct_8001C1EC_Total {
    Struct_8001C1EC_Total() { unk0 = 0.0f; }
    // Adds one; returns the share of the sum it has
    float fn_add(float weight) {
        float sum = unk0 + weight;
        float alpha = 1.0f;
        if (unk0 > 0.0f) {
            alpha = weight / sum;
        }
        unk0 = sum;
        return alpha;
    }

    /* 0x00 */ float unk0;
};

// 0x8001C1EC
bool Struct_8001BF64::fn_8001C1EC() {
    if (fn_isEmpty(&unkC) && unk8 != 0) {
        Struct_80007BC8* m = fn_8032C22C(unk4);
        for (int i = 0; i < unk4->unk4; i++) {
            *m = unk8[i];
            m++;
        }
        return true;
    }
    Struct_8001C1EC_Total total;
    Struct_80049D3C_Iter<Struct_8001E37C> it(&unkC);
    for (; it.fn_valid(); ++it) {
        Struct_8001E37C* a = *it;
        a->fn_8001E830();
        float alpha = total.fn_add(a->unk30);
        if (alpha > 0.99f) {
            RtAnimInterpolatorCopy(unk4->unk20, a->unkC);
        } else {
            RtAnimInterpolatorBlend(unk4->unk20, unk4->unk20, a->unkC, alpha);
        }
    }
    if (unk4->unk4 >= 1) {
        RpHAnimInterpFrame* f = (RpHAnimInterpFrame*)unk4->unk20->fn_frame(1);
        unk14 = *(const RwV3d*)&f->unk18;  // the frame's translation, copied as a vector
        unk30 = f->unk8;
        unk34 = f->unkC;
        unk38 = f->unk10;
        unk3C = f->unk14;
        if (unk2C & 1) {
            if (unk2C & 4) {
                f->unk18 = unk20.x;
                f->unk1C = unk20.y;
                f->unk20 = unk20.z;
                unk40 = 1.0f;
            } else {
                f->unk18 = 0.0f;
                f->unk1C = 0.0f;
                f->unk20 = 0.0f;
            }
        } else if (unk40 > 0.001f) {
            // Ease the root back to where the animations put it
            unk40 -= 0.05f;
            if (unk40 < 0.0f) {
                unk40 = 0.0f;
            }
            f->unk18 *= 1.0f - unk40;
            f->unk18 += unk20.x * unk40;
            f->unk1C *= 1.0f - unk40;
            f->unk1C += unk20.y * unk40;
            f->unk20 *= 1.0f - unk40;
            f->unk20 += unk20.z * unk40;
        } else {
            unk20 = *(const RwV3d*)&f->unk18;
        }
        if (unk2C & 2) {
            f->unk8 = 0.0f;
            f->unkC = 0.0f;
            f->unk10 = 0.0f;
            f->unk14 = 1.0f;
        }
    }
    RpHAnimHierarchyUpdateMatrices(unk4);
    return true;
}

// 0x8001C56C
Struct_8001E37C* Struct_8001BF64::fn_8001C56C(Struct_8001BDBC* anim, int x) {
    if (unk44 == 0) {
        if (unk4->unk20->maxInterpKeyFrameSize < anim->unk3C->interpInfo->interpKeyFrameSize) {
            return 0;
        }
        unk44 = anim->unk3C->interpInfo->typeID;
        RtAnimInterpolatorSetKeyFrameCallBacks(unk4->unk20, unk44);
        unk4->unk20->currentInterpKeyFrameSize = anim->unk3C->interpInfo->interpKeyFrameSize;
    } else if (unk44 != anim->unk3C->interpInfo->typeID) {
        return 0;
    }
    if (anim->unk4 != unk4->unk4) {
        return 0;
    }
    Struct_8001E37C* a = (Struct_8001E37C*)fn_800959F4(sizeof(Struct_8001E37C), 0);
    if (a->fn_8001E37C(anim, x)) {
        a->unk4 = unkC.unk4;
        a->unk0 = &unkC;
        unkC.unk4->unk0 = a;
        unkC.unk4 = a;
        return a;
    }
    fn_80095A24(a);
    return 0;
}

// 0x8001C6A0
bool Struct_8001BF64::fn_8001C6A0(Struct_8001E37C* a) {
    fn_8001C9D0(a);
    a->fn_8001E444();
    a->unk0->unk4 = a->unk4;
    a->unk4->unk0 = a->unk0;
    fn_80095A24(a);
    return true;
}

// 0x8001C704
void Struct_8001BF64::fn_8001C704() {
    Struct_80008A8C* a = unkC.unk0;
    while (a != &unkC) {
        fn_8001C6A0(static_cast<Struct_8001E37C*>(a));
        a = unkC.unk0;
    }
}

// Sets a vector
static inline void fn_set(Struct_80007C74* out, float x, float y, float z) {
    out->x = x;
    out->y = y;
    out->z = z;
}

// a - b
static inline void fn_setDifference(Struct_80007C74* out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.x - b.x, a.y - b.y, a.z - b.z);
}

// 0x8001C794
bool Struct_8001BF64::fn_8001C794(Struct_80007C74* center, float* radius) {
    bool first = true;
    Struct_80049D3C_Iter<Struct_8001E37C> it(&unkC);
    for (; it.fn_valid(); ++it) {
        Struct_8001E37C* a = *it;
        if (first) {
            first = false;
            *center = a->unk8->unk18;
            *radius = 0.02f + a->unk8->unk24;
        } else {
            Struct_8001BDBC* anim = a->unk8;
            Struct_80007C74 c = anim->unk18;
            float r = 0.02f + anim->unk24;
            Struct_80007C74 d;
            fn_setDifference(&d, c, *center);
            float dist = sqrtf(d.fn_lengthSq());
            if (dist + *radius < r) {
                // It's inside this one
                *center = c;
                *radius = r;
            } else if (dist + r > *radius) {
                // Grow to take this one in too
                float nr = 0.5f * (r + (dist + *radius));
                d *= (nr - *radius) / dist;
                *center += d;
                *radius = nr;
            }
        }
    }
    return !first;
}
