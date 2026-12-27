// The file name is made up (the original's isn't known).
// Keeps and draws the blob shadows: each caster's model is rendered into a texture, and the shadow
// is drawn on the triangles below it that the collision world has. The names are made up.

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
#include "engine/math/unk_80309484.h"
#include "engine/rendering/unk_803128D8.h"
#include <new>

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
    return a < b ? a : b;
}
static inline float fn_max(const float& a, const float& b) {
    return a > b ? a : b;
}

static inline void fn_normalize(Struct_80007C74* v) {
    float len = fn_length(*v);
    if (len == 0.0f) {
        v->x = v->y = v->z = 0.0f;
    } else {
        *v *= 1.0f / len;
    }
}

// The collision world of the level being played (0 if there's none)
static inline Struct_8001ED98* fn_collisionWorld() {
    return lbl_804E67C8 != 0 ? lbl_804E67C8->unk58 : 0;
}

// The renderer's pass for the shadows
static inline Struct_801788E0* fn_shadowPass() {
    return static_cast<Struct_801788E0*>(fn_80176014()->unk0.unk0[9]);
}

static inline void fn_set(RwV3d* v, float x, float y, float z) {
    v->x = x;
    v->y = y;
    v->z = z;
}

// Adds a corner of a shadow's polygon: uv is where it is in the shadow's box, across and along for
// the texture, and level is how high in the box it is (0 at the bottom, 1 at the caster's height), for
// how dark it is (darkest at the caster's height, fading to nothing at the bottom)
static inline void fn_addVertex(Struct_80009A94<Struct_800A14C0_Vertex3D>* verts,
                                const Struct_80007C74* p, const Struct_80007C74& uv, float level,
                                float alpha) {
    Struct_800A14C0_Vertex3D& v = verts->fn_add();
    Struct_80007C74 pos = *p;
    fn_set(&v.unk0, pos.x, pos.y, pos.z);
    v.unk1C = uv.x;
    v.unk20 = uv.z;
    float dark = sin(0.5f * (3.1415927f * level));
    v.unk18.red = 255;
    v.unk18.green = 255;
    v.unk18.blue = 255;
    v.unk18.alpha = (int)(alpha * dark);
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
        RwFrame* frame = static_cast<RwFrame*>(unk50->object.object.parent);
        if (frame != 0) {
            _rwObjectHasFrameSetFrame(unk50, 0);
            RwFrameDestroy(frame);
        }
        unk50->frameBuffer = 0;
        RwCameraDestroy(unk50);
    }
    fn_801D1710();
}

// This function isn't in the game: nothing calls it, so the linker left it out. It's guessed from
// unk50, the camera, which is only made for this, and from the order of the two empty virtual
// functions: a call of fn_vt24_Shadow puts that one first. Its name and body are a guess
void Struct_801CFCE0::fn_renderTextures() {
    Struct_801CFCE0_Table::Iterator it;
    for (it = unk4.First(); it.IsValid(); it.Inc()) {
        Struct_801CFC2C* caster = it->fn_caster();
        if (caster != 0) {
            caster->fn_vt24_Shadow(unk50);
        }
    }
}

// The scale that takes lo..hi to a length of 1. Only inlined copies are in the game: the name is
// ours, and the helper's form is a guess
static float fn_scale(float lo, float hi) {
    return 1.0f / (hi - lo);
}

// Makes m the transform that takes the box x0..x1, y0..y1, z0..z1 to 0..1 on each axis
static inline void fn_boxTransform(Struct_80007BC8* m, float x0, float y0, float z0, float x1,
                                   float y1, float z1) {
    m->unkC = 0;
    m->unk0.x = fn_scale(x0, x1);
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.5f - (x1 + x0) / (2.0f * (x1 - x0));
    m->unk0.y = 0.0f;
    m->unk10.y = fn_scale(y0, y1);
    m->unk20.y = 0.0f;
    m->unk30.y = 0.5f - (y1 + y0) / (2.0f * (y1 - y0));
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = fn_scale(z0, z1);
    m->unk30.z = 0.5f - (z1 + z0) / (2.0f * (z1 - z0));
}

// How far a box's middle is from its sides. Only inlined copies are in the game: the name is ours,
// and the helper's form is a guess
static float fn_halfSize(float size) {
    float half = 0.5f * size;
    return half;
}

// 0x801CFEFC
// Draws the shadows. Each one is a box hanging below its caster, as deep as the caster says: the
// triangles of the collision world in it are kept (and collected again when the caster has moved
// too far), clipped to it and drawn with the caster's texture, fading as the camera gets further.
void Struct_801CFCE0::fn_801CFEFC() {
    Struct_80023FF8* camera = lbl_804E6A18 != 0 ? lbl_804E6A18->fn_8010C1A0() : 0;
    if (camera == 0) {
        return;
    }
    // The camera's position (zeroed first)
    Struct_80007C74 eye;
    eye.x = eye.y = eye.z = 0.0f;
    eye = RwFrameGetLTM(camera->unk6C)->pos;

    Struct_801CFCE0_Table::Iterator it;
    it = unk4.First();
    while (it.IsValid()) {
        Struct_801CFCCC* s = it.Resolve();
        // Set when the shadow is to be taken away: its caster has gone, or isn't casting it now
        bool remove = false;
        Struct_801CFC2C* caster = s->fn_caster();
        if (caster != 0) {
            float width = caster->fn_width();
            float depth = caster->fn_depth();
            caster->fn_vt20_Shadow(&width, &depth);
            float radius = fn_max(width, depth);
            float height = caster->fn_height();
            float halfHeight = fn_halfSize(height);
            RwTexture* texture = static_cast<RwTexture*>(caster->fn_vt0C_Shadow());
            Struct_80007C74 pos;
            caster->fn_vt14_Shadow(&pos);
            Struct_8006E550* room = caster->fn_vt18_Shadow();
            if (caster->fn_vt10_Shadow() && room != 0) {
                float distSq = (eye - pos).fn_lengthSq();
                if (distSq < caster->unk8 * caster->unk8) {
                    // Whether it has moved out of the box the triangles were collected in
                    Struct_80007C74 old(s->unk10.x, s->unk10.y, s->unk10.z);
                    Struct_80007C74 now(pos.x, pos.y, pos.z);
                    Struct_80007C74 moved = old - now;
                    moved.y = 0.0f;
                    bool stale = radius + fn_length(moved) > s->unk1C;
                    if (fabsf(old.y + height - now.y) >= 0.9f * halfHeight) {
                        stale = true;
                    }
                    if (s->unk1C == 0.0f || stale) {
                        // Collect the triangles again, from a box four times as wide
                        Struct_80007C74 center;
                        float size = 4.0f * radius;
                        Struct_80007C74 extent(size, height, size);
                        center = pos;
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
                    Struct_80007C74 fwd = caster->fn_vt1C_Shadow()->at;
                    Struct_80007C74 down(0.0f, -1.0f, 0.0f);
                    Struct_80007C74 at = fwd;
                    Struct_80007C74 right;
                    at.y = 0.0f;
                    if (fn_isZero(at)) {
                        at = Struct_80007C74(0.0f, 0.0f, 1.0f);
                    } else {
                        fn_normalize(&at);
                    }
                    right.x = at.z;
                    right.y = 0.0f;
                    right.z = -at.x;
                    width *= fn_length(at);
                    depth *= fn_length(right);
                    fn_normalize(&at);
                    fn_normalize(&right);

                    // From the world to the box
                    Struct_80007BC8 view;
                    view.fn_identity();
                    view.unk0.x = right.x;
                    view.unk0.y = right.y;
                    view.unk0.z = right.z;
                    Struct_80007C74 up = -down;
                    view.unk10.x = up.x;
                    view.unk10.y = up.y;
                    view.unk10.z = up.z;
                    view.unk20.x = at.x;
                    view.unk20.y = at.y;
                    view.unk20.z = at.z;
                    view.unk30.x = pos.x;
                    view.unk30.y = pos.y;
                    view.unk30.z = pos.z;

                    Struct_80007BC8 toBox;
                    // The box itself, on its own axes: the caster is in the middle of its top
                    float x0 = -depth;
                    float x1 = depth;
                    float y0 = -height;
                    float y1 = 0.0f;
                    float z0 = -width;
                    float z1 = width;
                    fn_boxTransform(&toBox, x0, y0, z0, x1, y1, z1);
                    fn_80094788(&view);
                    fn_800953D0(reinterpret_cast<RwMatrixTag*>(&toBox),
                                reinterpret_cast<RwMatrixTag*>(&view));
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
                                Struct_80007C74 uv;
                                const Struct_80007C74* p = &clipped[0];
                                fn_transform(&uv, p, &toBox);
                                fn_addVertex(&unk30, p, uv, fn_clamp(uv.y, 0.0f, 1.0f), alpha);
                                p = &clipped[j + 1];
                                fn_transform(&uv, p, &toBox);
                                fn_addVertex(&unk30, p, uv, fn_clamp(uv.y, 0.0f, 1.0f), alpha);
                                p = &clipped[j + 2];
                                fn_transform(&uv, p, &toBox);
                                fn_addVertex(&unk30, p, uv, fn_clamp(uv.y, 0.0f, 1.0f), alpha);
                            }
                        }
                    }

                    if (unk30.unk4 != 0 && texture != 0) {
                        Struct_801788E0* pass = fn_shadowPass();
                        // The texture, blended (source alpha, inverse source alpha) without depth
                        // writes, its own filter, clamped
                        pass->fn_80178CFC(1, reinterpret_cast<int>(texture->raster));
                        pass->fn_80178CFC(0xC, 1);
                        pass->fn_80178CFC(8, 0);
                        pass->fn_80178CFC(9, texture->filterAddressing & 0xFF);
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
            Struct_801CFCCC* s = unk4.Remove(it);
            s->~Struct_801CFCCC();
            fn_80095A24(s);
        } else {
            it.Inc();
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
            (world->unk8 - model->unk30 < 2 || o->unkAC)) {
            reinterpret_cast<Struct_801CFCE0*>(reinterpret_cast<char*>(world) + 0x1C4)
                ->fn_801D15DC(o);
        }
    }
}

// 0x801D15DC
// Adds a shadow for caster (if it hasn't one)
void Struct_801CFCE0::fn_801D15DC(Struct_801CFC2C* caster) {
    unsigned int key = (unsigned int)caster;
    if (unk4.Find(key) == 0) {
        Struct_801CFCCC* s = (Struct_801CFCCC*)fn_800959F4(sizeof(Struct_801CFCCC), 0);
        new (s) Struct_801CFCCC;
        s->fn_801CFCCC(caster);
        caster->unk14 = s;
        s->unk8 = 0;
        s->unkC = 0;
        s->unk1C = 0.0f;
        unk4.Insert(s);
    }
}

// 0x801D1688
void Struct_801CFCE0::fn_801D1688(Struct_801CFC2C* caster) {
    unsigned int key = (unsigned int)caster;
    Struct_801CFCCC* s = unk4.Find(key);
    if (s != 0) {
        unk4.Remove(s);
        s->~Struct_801CFCCC();
        fn_80095A24(s);
    }
}

// 0x801D1710
void Struct_801CFCE0::fn_801D1710() {
    Struct_801CFCE0_Table::Iterator it;
    it = unk4.First();
    while (it.IsValid()) {
        Struct_801CFCCC* s = unk4.Remove(it);
        s->~Struct_801CFCCC();
        fn_80095A24(s);
    }
}
