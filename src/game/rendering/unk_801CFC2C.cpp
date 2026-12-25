// The file name is made up (the original's isn't known).
// Keeps and draws the blob shadows: each caster's model is rendered into a texture, and the shadow
// is drawn on the triangles below it that the collision world has. The names are made up.
// NON-MATCHING: 3 functions

#include "game/rendering/unk_801CFC2C.h"
#include "game/camera/unk_801CDD44.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/math/unk_80093398.h"
#include "engine/math/unk_80093884.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include <new>

struct RwBBox {
    /* 0x00 */ RwV3d sup;
    /* 0x0C */ RwV3d inf;
};

// RenderWare's texture (only the parts used)
struct RwTexture {
    /* 0x00 */ RwRaster* unk0;
    /* 0x04 */ int unk4[0x13];
    /* 0x50 */ unsigned int unk50;  // how it's filtered (the low byte) and addressed
};

extern "C" {
RwCamera* RwCameraCreate();
bool RwCameraDestroy(RwCamera* camera);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RpWorld* RpWorldCreate(RwBBox* box);
bool RpWorldDestroy(RpWorld* world);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
}

inline Struct_80007C74::Struct_80007C74() {}

static inline float fn_min(const float& a, const float& b) {
    // NON-MATCHING: first draft
    return a < b ? a : b;
}
static inline float fn_max(const float& a, const float& b) {
    // NON-MATCHING: first draft
    return a > b ? a : b;
}

static inline void fn_normalize(Struct_80007C74* v) {
    // NON-MATCHING: first draft
    float len = fn_length(*v);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        *v *= 1.0f / len;
    }
}

// The collision world of the level being played (0 if there's none)
static inline Struct_8001ED98* fn_collisionWorld() {
    // NON-MATCHING: first draft
    return lbl_804E67C8 != 0 ? lbl_804E67C8->unk58 : 0;
}

// The renderer's pass for the shadows
static inline Struct_801788E0* fn_shadowPass() {
    // NON-MATCHING: first draft
    return static_cast<Struct_801788E0*>(fn_80176014()->unk0.unk0[9]);
}

// Starts a walk over the hash table
static inline void fn_begin(Struct_801D18C8* table, Struct_801D1A50* it) {
    // NON-MATCHING: first draft
    it->unk0 = 0;
    it->unk4 = 0;
    it->unk8 = 0;
    Struct_801CFCCC* first = 0;
    unsigned int bucket = 0;
    while (first == 0 && bucket < table->unk8) {
        first = table->unk0[bucket++];
    }
    it->unk0 = table;
    it->unk4 = first;
    it->unk8 = bucket;
}
// Moves the walk on to the next shadow
static inline void fn_next(Struct_801D1A50* it) {
    // NON-MATCHING: first draft
    if (it->unk4 != 0) {
        it->unk4 = it->unk4->unk0;
    }
    while (it->unk4 == 0 && it->unk8 < it->unk0->unk8) {
        it->unk4 = it->unk0->unk0[it->unk8++];
    }
}

// Makes m the transform that takes the box min..max to 0..1 on each axis
static inline void fn_boxTransform(Struct_80007BC8* m, const Struct_80007C74& min,
                                   const Struct_80007C74& max) {
    // NON-MATCHING: first draft
    m->unkC = 0;
    m->unk0.x = 1.0f / (max.x - min.x);
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.5f - (max.x + min.x) / (2.0f * (max.x - min.x));
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f / (max.y - min.y);
    m->unk20.y = 0.0f;
    m->unk30.y = 0.5f - (max.y + min.y) / (2.0f * (max.y - min.y));
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f / (max.z - min.z);
    m->unk30.z = 0.5f - (max.z + min.z) / (2.0f * (max.z - min.z));
}

static inline void fn_set(RwV3d* v, float x, float y, float z) {
    // NON-MATCHING: first draft
    v->x = x;
    v->y = y;
    v->z = z;
}

// Adds a corner of a shadow's polygon: m gives where it is in the shadow's box, across and along for
// the texture, and down from the caster for how dark it is (darkest half way down)
static inline void fn_addVertex(Struct_80009A94<Struct_800A14C0_Vertex3D>* verts,
                                const Struct_80007C74* polygon, int i, const Struct_80007BC8* m,
                                float alpha) {
    // NON-MATCHING: first draft
    const Struct_80007C74& p = polygon[i];
    Struct_80007C74 uv;
    fn_transform(&uv, &p, m);
    float down = fn_clamp(uv.y, 0.0f, 1.0f);
    Struct_800A14C0_Vertex3D& v = verts->fn_add();
    fn_set(&v.unk0, p.x, p.y, p.z);
    v.unk1C = uv.x;
    v.unk20 = uv.z;
    float dark = sin(0.5f * (3.1415927f * down));
    v.unk18.red = 255;
    v.unk18.green = 255;
    v.unk18.blue = 255;
    v.unk18.alpha = alpha * dark;
}

// 0x801CFC2C
Struct_801CFC2C::Struct_801CFC2C() {
    unk4 = 0;
    unk5 = 0;
    unk6 = 0;
    unk14 = 0;
    unk8 = 25.0f;
    unkC = 0.0f;
}

// 0x801CFC60
Struct_801CFC2C::~Struct_801CFC2C() {
    if (unk14 != 0) {
        unk14->fn_801CFCCC(0);
    }
}

// 0x801CFCCC
void Struct_801CFCCC::fn_801CFCCC(Struct_801CFC2C* caster) {
    unk20 = caster;
    if (caster != 0) {
        unk24 = (unsigned int)caster;
    }
}

inline Struct_801CFCCC::~Struct_801CFCCC() {
    // NON-MATCHING: first draft
    if (unk8 != 0) {
        fn_80095A24(unk8);
    }
    if (unk20 != 0) {
        unk20->unk14 = 0;
    }
}

// 0x801CFCE0
Struct_801CFCE0::Struct_801CFCE0() : unk4(32) {
    unk50 = RwCameraCreate();
    _rwObjectHasFrameSetFrame(unk50, RwFrameCreate());
    static const RwBBox box = {{100000.0f, 100000.0f, 100000.0f},
                               {-100000.0f, -100000.0f, -100000.0f}};
    RwBBox b = box;
    unk54 = RpWorldCreate(&b);
    RpWorldAddCamera(unk54, unk50);
}

// 0x801CFDD0
Struct_801CFCE0::~Struct_801CFCE0() {
    if (unk50 != 0) {
        if (unk54 != 0) {
            RpWorldRemoveCamera(unk54, unk50);
            RpWorldDestroy(unk54);
        }
        RwFrame* frame = unk50->unk4;
        if (frame != 0) {
            _rwObjectHasFrameSetFrame(unk50, 0);
            RwFrameDestroy(frame);
        }
        unk50->unk60 = 0;
        RwCameraDestroy(unk50);
    }
    fn_801D1710();
}

// 0x801CFEFC
// Draws the shadows. Each one is a box hanging below its caster, as deep as the caster says: the
// triangles of the collision world in it are kept (and collected again when the caster has moved
// too far), clipped to it and drawn with the caster's texture, fading as the camera gets further.
void Struct_801CFCE0::fn_801CFEFC() {
    // NON-MATCHING: first draft
    Struct_80023FF8* camera = lbl_804E6A18 != 0 ? lbl_804E6A18->fn_8010C1A0() : 0;
    if (camera == 0) {
        return;
    }
    Struct_80007C74 eye = RwFrameGetLTM(camera->unk6C)->unk30;

    Struct_801D1A50 it;
    Struct_801D18C8* list = &unk4;
    fn_begin(list, &it);
    Struct_801CFCCC* s;
    while ((s = it.unk4) != 0) {
        // Set when the shadow is to be taken away: its caster has gone, or isn't casting it now
        bool remove = false;
        Struct_801CFC2C* caster = s->unk20;
        if (caster != 0) {
            float width = caster->unk4 * (1.0f / 255.0f);
            float depth = caster->unk5 * (1.0f / 255.0f);
            caster->fn_vt20_Shadow(&width, &depth);
            float radius = fn_max(width, depth);
            float height = caster->unk6 * (1.0f / 255.0f);
            float halfHeight = 0.5f * height;
            RwTexture* texture = static_cast<RwTexture*>(caster->fn_vt0C_Shadow());
            Struct_80007C74 pos;
            caster->fn_vt14_Shadow(&pos);
            Struct_8006E550* room = caster->fn_vt18_Shadow();
            if (caster->fn_vt10_Shadow() && room != 0) {
                float distSq = (eye - pos).fn_lengthSq();
                if (distSq < caster->unk8 * caster->unk8) {
                    // Whether it has moved out of the box the triangles were collected in
                    Struct_80007C74 old = s->unk10;
                    Struct_80007C74 moved = old - pos;
                    moved.y = 0.0f;
                    bool stale = radius + fn_length(moved) > s->unk1C;
                    if (fabsf(old.y + height - pos.y) >= 0.9f * halfHeight) {
                        stale = true;
                    }
                    if (s->unk1C == 0.0f || stale) {
                        // Collect the triangles again, from a box four times as wide
                        Struct_80007C74 center = pos;
                        float size = 4.0f * radius;
                        Struct_80007C74 extent(size, height, size);
                        center.y -= height;
                        s->unk10 = center;
                        s->unk1C = size;
                        unk40.fn_resize(0);
                        unk20.fn_resize(0);
                        Struct_8001ED98* world = fn_collisionWorld();
                        if (world != 0 &&
                            world->fn_80014A6C(&center, &extent, &unk40, -1, (unsigned int)room,
                                               false, false)) {
                            // Nothing falls on the objects of kind 5
                            unsigned int n = 0;
                            while (n < unk40.unk4) {
                                if (unk40.unk0[n]->unk48 == 5) {
                                    unk40.fn_removeAt(n);
                                } else {
                                    n++;
                                }
                            }
                            for (unsigned int i = 0; i < unk40.unk4; i++) {
                                unk10.fn_resize(0);
                                if (unk40.unk0[i]->fn_8000A5AC(&center, &extent, &unk10)) {
                                    for (unsigned int j = 0; j < unk10.unk4; j++) {
                                        Struct_8000DBA0 poly;
                                        if (unk40.unk0[i]->fn_8000A5D4(unk10.unk0[j], &poly) &&
                                            poly.unk0.y > 0.087f) {
                                            Struct_801CFEFC_Tri& tri = unk20.fn_add();
                                            tri.unk0[0] = poly.unkC[0];
                                            tri.unk0[1] = poly.unkC[1];
                                            tri.unk0[2] = poly.unkC[2];
                                            tri.unk24 = poly.unk0;
                                        }
                                    }
                                }
                            }
                        }
                        if (s->unk8 != 0) {
                            fn_80095A24(s->unk8);
                            s->unk8 = 0;
                        }
                        if (unk20.unk4 != 0) {
                            s->unk8 = static_cast<Struct_801CFEFC_Tri*>(
                                fn_800959F4(unk20.unk4 * sizeof(Struct_801CFEFC_Tri), 1));
                            memcpy(s->unk8, unk20.unk0, unk20.unk4 * sizeof(Struct_801CFEFC_Tri));
                        }
                        s->unkC = unk20.unk4;
                    }

                    // The box: turned the way the caster faces, but level
                    Struct_80093398 box;
                    Struct_80007C74 at = caster->fn_vt1C_Shadow()->unk20;
                    Struct_80007C74 down(0.0f, -1.0f, 0.0f);
                    at.y = 0.0f;
                    if (fn_isZero(at)) {
                        at = Struct_80007C74(0.0f, 0.0f, 1.0f);
                    } else {
                        fn_normalize(&at);
                    }
                    Struct_80007C74 right(at.z, 0.0f, -at.x);
                    width *= fn_length(at);
                    depth *= fn_length(right);
                    fn_normalize(&at);
                    fn_normalize(&right);

                    // From the world to the box
                    Struct_80007BC8 view;
                    view.fn_identity();
                    view.unk0 = Struct_800059D4(right.x, right.y, right.z);
                    view.unk10 = Struct_800059D4(-down.x, -down.y, -down.z);
                    view.unk20 = Struct_800059D4(at.x, at.y, at.z);
                    view.unk30 = Struct_800059D4(pos.x, pos.y, pos.z);
                    Struct_80007BC8 toBox;
                    fn_boxTransform(&toBox, Struct_80007C74(-depth, -height, -width),
                                    Struct_80007C74(depth, 0.0f, width));
                    fn_80094788(&view);
                    fn_800953D0(reinterpret_cast<RwMatrix*>(&toBox),
                                reinterpret_cast<RwMatrix*>(&view));
                    box.fn_80092254(depth, width, 0.0f, height, &pos, &down, &right, &at);

                    // Clip the triangles to it, as fans
                    Struct_80007C74 clipped[16];
                    unk30.fn_resize(0);
                    float far = caster->unk8;
                    float dist = sqrtf(distSq);
                    float alpha = 127.5f * fn_min(1.0f, (far - dist) / caster->unkC);
                    for (unsigned int i = 0; i < s->unkC; i++) {
                        int count = box.fn_80093398(s->unk8[i].unk0, 3, clipped, ~0);
                        if (count != 0) {
                            for (int j = 0; j < count - 2; j++) {
                                fn_addVertex(&unk30, clipped, 0, &toBox, alpha);
                                fn_addVertex(&unk30, clipped, j + 1, &toBox, alpha);
                                fn_addVertex(&unk30, clipped, j + 2, &toBox, alpha);
                            }
                        }
                    }

                    if (unk30.unk4 != 0 && texture != 0) {
                        Struct_801788E0* pass = fn_shadowPass();
                        // The texture, blended (source alpha, inverse source alpha) without depth
                        // writes, its own filter, clamped
                        pass->fn_80178CFC(1, reinterpret_cast<int>(texture->unk0));
                        pass->fn_80178CFC(0xC, 1);
                        pass->fn_80178CFC(8, 0);
                        pass->fn_80178CFC(9, texture->unk50 & 0xFF);
                        pass->fn_80178CFC(2, 3);
                        pass->fn_80178CFC(0xA, 5);
                        pass->fn_80178CFC(0xB, 6);
                        Struct_800A14C0_Vertex3D* v = pass->fn_80178D84(3, unk30.unk4, 0x19);
                        memcpy(v, unk30.unk0, unk30.unk4 * sizeof(Struct_800A14C0_Vertex3D));
                    }
                }
            } else {
                remove = true;
            }
        } else {
            remove = true;
        }
        if (remove) {
            Struct_801CFCCC* s = unk4.fn_801D1A50(&it);
            s->~Struct_801CFCCC();
            fn_80095A24(s);
        } else {
            fn_next(&it);
        }
    }
}

// 0x801D154C
void fn_801D154C(Struct_80042090* part) {
    Struct_801CED34* o = static_cast<Struct_801CED34*>(part->Struct_80023F8C::unk4);
    if (o->unk96) {
        Struct_8005DF84* world = o->unk50;
        Struct_80042090* model = o->fn_801CF754();
        if (model != 0 && world != 0 &&
            ((unsigned int)(world->unk8 - model->unk30) < 2 || o->unkAC)) {
            reinterpret_cast<Struct_801CFCE0*>(reinterpret_cast<char*>(world) + 0x1C4)
                ->fn_801D15DC(o);
        }
    }
}

// 0x801D15DC
// Adds a shadow for caster (if it hasn't one)
void Struct_801CFCE0::fn_801D15DC(Struct_801CFC2C* caster) {
    unsigned int key = (unsigned int)caster;
    if (unk4.fn_801D1B0C(key) == 0) {
        Struct_801CFCCC* s = (Struct_801CFCCC*)fn_800959F4(sizeof(Struct_801CFCCC), 0);
        new (s) Struct_801CFCCC;
        s->fn_801CFCCC(caster);
        caster->unk14 = s;
        s->unk8 = 0;
        s->unkC = 0;
        s->unk1C = 0.0f;
        unk4.fn_801D198C(s);
    }
}

// 0x801D1688
void Struct_801CFCE0::fn_801D1688(Struct_801CFC2C* caster) {
    unsigned int key = (unsigned int)caster;
    Struct_801CFCCC* s = unk4.fn_801D1B0C(key);
    if (s != 0) {
        unk4.fn_801D19F4(s);
        s->~Struct_801CFCCC();
        fn_80095A24(s);
    }
}

// 0x801D1710
void Struct_801CFCE0::fn_801D1710() {
    // NON-MATCHING: first draft
    Struct_801D1A50 it;
    Struct_801D18C8* list = &unk4;
    fn_begin(list, &it);
    while (it.unk4 != 0) {
        Struct_801CFCCC* s = unk4.fn_801D1A50(&it);
        s->~Struct_801CFCCC();
        fn_80095A24(s);
    }
}

// 0x801D18C0
void Struct_801CFC2C::fn_vt24_Shadow(RwCamera* camera) {
}

// 0x801D18C4
void Struct_801CFC2C::fn_vt20_Shadow(float* x, float* y) {
}

// 0x801D18C8
Struct_801D18C8::Struct_801D18C8(unsigned int size) {
    unk8 = size;
    unk0 = new Struct_801CFCCC*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x801D1938
Struct_801D18C8::~Struct_801D18C8() {
    delete[] unk0;
}

// 0x801D198C
Struct_801CFCCC* Struct_801D18C8::fn_801D198C(Struct_801CFCCC* n) {
    // NON-MATCHING: first draft
    unsigned int key = n->unk24;
    Struct_801CFCCC** slot = &unk0[(unk8 - 1) & key];
    Struct_801CFCCC* p;
    while ((p = *slot) != 0) {
        int diff = key - p->unk24;
        if (diff == 0) {
            return p;
        }
        if (diff < 0) {
            break;
        }
        slot = &p->unk0;
    }
    n->unk0 = p;
    *slot = n;
    unk4++;
    return 0;
}

// 0x801D19F4
Struct_801CFCCC* Struct_801D18C8::fn_801D19F4(Struct_801CFCCC* n) {
    Struct_801CFCCC** slot = &unk0[(unk8 - 1) & n->unk24];
    Struct_801CFCCC* p;
    while ((p = *slot) != 0) {
        if (n == p) {
            *slot = n->unk0;
            unk4--;
            return n;
        }
        slot = &p->unk0;
    }
    return 0;
}

// 0x801D1A50
Struct_801CFCCC* Struct_801D18C8::fn_801D1A50(Struct_801D1A50* it) {
    if (it->unk4 != 0) {
        Struct_801CFCCC* n = it->unk4;
        if (it->unk4 != 0) {
            it->unk4 = it->unk4->unk0;
        }
        while (it->unk4 == 0 && it->unk8 < it->unk0->unk8) {
            it->unk4 = it->unk0->unk0[it->unk8++];
        }
        return fn_801D19F4(n);
    }
    return 0;
}

// 0x801D1B0C
Struct_801CFCCC* Struct_801D18C8::fn_801D1B0C(const unsigned int& key) {
    for (Struct_801CFCCC* n = unk0[(unk8 - 1) & key]; n != 0; n = n->unk0) {
        int d = n->unk24 - key;
        if (d == 0) {
            return n;
        }
        if (d > 0) {
            return 0;
        }
    }
    return 0;
}
