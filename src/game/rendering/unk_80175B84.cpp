// The file name is made up (the original's isn't known).
// The renderer of the world: it makes the passes, gives every atomic its render callback, culls and
// turns the atomics as they're rendered, puts each in its pass, and draws the passes. It also fills
// the screen with a colour and draws the bars round a wide picture. The names are made up.
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/math/unk_80093884.h"
#include "engine/math/unk_80309484.h"
#include "engine/rendering/unk_80310BE0.h"
#include "engine/camera/unk_8030B280.h"
#include "engine/objects/unk_8030D72C.h"
#include "engine/objects/unk_803508D0.h"
#include "engine/rendering/unk_80342E30.h"
#include "engine/rendering/unk_80342FBC.h"

struct RpGeometry;

// The data the game keeps in a clump: the sphere its atomics are culled by
struct Struct_801755DC_ClumpData {
    /* 0x00 */ RwSphere* unk0;
};

extern "C" {
RpWorld* RpWorldCreate(RwBBox* bbox);
bool RpWorldDestroy(RpWorld* world);
RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*callback)(RpAtomic* atomic, void* data),
                              void* data);
const RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic);
int RwCameraFrustumTestSphere(const RwCamera* camera, const RwSphere* sphere);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis, float angle, int combine);
RwMatrixTag* RwMatrixScale(RwMatrixTag* m, const RwV3d* scale, int combine);
// The particle plugin's: an atomic's emitter, and updating it by *dt
Struct_80342E30* RpPrtStdAtomicGetEmitter(const RpAtomic* atomic);
RpAtomic* RpPrtStdAtomicUpdate(RpAtomic* atomic, void* dt);
extern int _rpPTankAtomicDataOffset;
// Where a property is in an emitter or a particle, and clearing an emitter's particles
int RpPrtStdPropTabGetPropOffset(void* props, int id);
void fn_800AF070(Struct_80342E30* emitter);
}

// Where in a clump its data is (RenderWare's plugin offset)
// unk_800AB6D8.cpp
extern int lbl_804E6944;
// The frame's time
// unk_8002096C.cpp
extern unsigned int lbl_804E6784;

// The sphere an atomic is culled by when its data has a radius
RwSphere lbl_804C3198;
// The material the render states are set for
RpMaterial* lbl_804E5A60 = (RpMaterial*)-1;
// Whether the last atomic culled by the frustum was seen
int lbl_804E6A38;
// The renderer
Struct_80175B84* lbl_804E6A3C;
// Whether a frame is being put together
bool lbl_804E6A40;

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

// 0x80175B84
// Makes the renderer and its passes, once
Struct_80175B84* fn_80175B84() {
    if (lbl_804E6A3C != 0) {
        return 0;
    }
    lbl_804E6A3C = new Struct_80175B84;
    lbl_804E6A3C->fn_80176274(0x30, 5)->unk10 = "SkyBox";
    lbl_804E6A3C->fn_80176274(0x10, 0xD)->unk10 = "Diffuse0";
    lbl_804E6A3C->fn_80176274(0x10, 1)->unk10 = "Diffuse1";
    lbl_804E6A3C->fn_80176274(0x10, 1)->unk10 = "Diffuse2";
    lbl_804E6A3C->fn_80176274(0x10, 1)->unk10 = "DiffuseSkin";
    lbl_804E6A3C->fn_80176274(0x90, 0x11)->unk10 = "Decal";
    lbl_804E6A3C->fn_80176274(0x1000, 1)->unk10 = "Fx";
    lbl_804E6A3C->fn_80176274(0x11, 5)->unk10 = "DiffuseX";
    lbl_804E6A3C->fn_80176274(0x1000, 1)->unk10 = "Fx2";
    lbl_804E6A3C->fn_80176274(0x1000, 0x11)->unk10 = "FxDecal";
    lbl_804E6A3C->fn_80176274(0x2000, 1)->unk10 = "2D";
    lbl_804E6A3C->fn_80176274(0x2000, 1)->unk10 = "Flash";
    lbl_804E6A3C->unkD04.fn_resize(1);
    lbl_804E6A3C->unkD04.unk0[0].unk0 = -1;
    RwBBox bbox;
    bbox.sup.x = bbox.sup.y = bbox.sup.z = 3.4028235e38f;
    bbox.inf.x = bbox.inf.y = bbox.inf.z = -3.4028235e38f;
    lbl_804E6A3C->unk4C = RpWorldCreate(&bbox);
    return lbl_804E6A3C;
}

inline Struct_80175B84::~Struct_80175B84() {
    for (unsigned int i = 0; i < unk0.unk4; i++) {
        delete unk0.unk0[i];
    }
    unk10.fn_800AB7CC();
    if (unk4C != 0) {
        RpWorldDestroy(unk4C);
    }
}

// 0x80175E68
// Frees the renderer
bool fn_80175E68() {
    if (lbl_804E6A3C == 0) {
        return false;
    }
    delete lbl_804E6A3C;
    lbl_804E6A3C = 0;
    return true;
}

// 0x80175F98
// Lets go of the animated materials and empties the passes
bool Struct_80175B84::fn_80175F98() {
    unk10.fn_800AB7CC();
    for (unsigned int i = 0; i < unk0.unk4; i++) {
        unk0.unk0[i]->fn_vt0C();
    }
    return true;
}

// 0x80176014
Struct_80175B84* fn_80176014() {
    return lbl_804E6A3C;
}

// 0x8017601C
// Gives an atomic the renderer's render callback; a particle emitter is run once through to find how
// big it gets, and its point tank's blending is set
extern "C" RpAtomic* fn_8017601C(RpAtomic* atomic, void* data) {
    Struct_800AF0F4* atomicData = fn_atomicData(atomic);
    if (atomicData->unk28 == 0) {
        atomicData->unk28 = atomic->renderCallBack;
        atomic->renderCallBack = fn_80176670;
        if (atomic->renderCallBack == 0) {
            atomic->renderCallBack = AtomicDefaultRenderCallBack;
        }
    }
    Struct_80342E30* emitter = RpPrtStdAtomicGetEmitter(atomic);
    if (emitter != 0) {
        atomicData->unk10 |= 0x4000;
        Struct_80342E30_Standard* standard = reinterpret_cast<Struct_80342E30_Standard*>(
            (char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, 1));
        float dt = 0.0f;
        float life = standard->unk54 + standard->unk58;
        emitter->unk4 &= ~0x18;
        RpPrtStdAtomicUpdate(atomic, &dt);
        emitter->unk4 |= 0x18;
        if (atomicData->unkC == 0.0f) {
            float t;
            float radius = 0.0f;
            dt = 1.0f / 60.0f;
            for (t = 0.0f; t <= life; t += dt) {
                RpPrtStdAtomicUpdate(atomic, &dt);
                if (emitter->unk24 > radius) {
                    radius = emitter->unk24;
                }
            }
            fn_atomicData(atomic)->unkC = radius;
            fn_800AF070(emitter);
            standard->unk8 = 0.0f;
            standard->unk3C = 0.0f;
            standard->unk40 = 0.0f;
        }
        Struct_80342E30_PTank* tank = reinterpret_cast<Struct_80342E30_PTank*>(
            (char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, 6));
        (*(RpPTankAtomicExtPrv**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->publicData.srcBlend = 5;
        (*(RpPTankAtomicExtPrv**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->publicData.dstBlend = 6;
        (*(RpPTankAtomicExtPrv**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->instFlags |= 0x10000000;
        (*(RpPTankAtomicExtPrv**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->publicData.vertexAlphaBlend = 1;
        tank->unk4 = 0;
    }
    return atomic;
}

// 0x80176220
bool Struct_80175B84::fn_80176220(RpClump* clump, int x) {
    unk10.fn_800AB8AC(clump);
    RpClumpForAllAtomics(clump, fn_8017601C, this);
    return true;
}

// 0x80176274
Struct_801771E0* Struct_80175B84::fn_80176274(int type, int flags) {
    Struct_801771E0* pass = 0;
    switch (type) {
    case 0x30:
        pass = new Struct_801786C8(this, type, flags);
        break;
    case 0x10:
        pass = new Struct_80177750(this, type, flags);
        break;
    case 0x11:
        pass = new Struct_80177E44(this, type, flags);
        break;
    case 0x1000:
        pass = new Struct_801788E0(this, type, flags);
        break;
    case 0x2000:
        pass = new Struct_80179030(this, type, flags);
        break;
    case 0x90:
        pass = new Struct_80177750(this, type, flags);
        break;
    }
    unk0.fn_80009A94(pass);
    return pass;
}

// 0x80176448
bool Struct_80175B84::fn_80176448(RwCamera* camera, int stamp) {
    if (lbl_804E6A40) {
        return false;
    }
    unkF4 = stamp;
    unsigned int n = unk0.fn_count();
    unk50 = camera;
    for (unsigned int i = 0; i < n; i++) {
        unk0[i]->fn_vt10();
    }
    lbl_804E6A40 = true;
    lbl_804E5A60 = (RpMaterial*)-1;
    return true;
}

// 0x801764F0
// Draws the passes
bool Struct_80175B84::fn_801764F0() {
    lbl_804E6A40 = false;
    unsigned int n = unk0.fn_count();
    RwCameraBeginUpdate(unk50);
    fn_setRenderState(8, 1);
    fn_setRenderState(6, 1);
    fn_setRenderState(0x10, 1);
    fn_setRenderState(0xF, unk100);
    unk50->fogPlane = unkFC;
    if (unkF8 != 0) {
        fn_setRenderState(0xE, 1);
    } else {
        fn_setRenderState(0xE, 1);
        fn_setRenderState(0xE, 0);
    }
    unk104 = unk100;
    for (unsigned int i = 0; i < n; i++) {
        unk0[i]->fn_vt14();
    }
    fn_setRenderState(0xE, 0);
    RwCameraEndUpdate(unk50);
    unk50 = 0;
    return true;
}

// Whether a clump has a sphere of its own
static inline bool fn_hasSphere(const Struct_801755DC_ClumpData* data) {
    return data != 0 && data->unk0 != 0;
}

// Where a sphere is against the frustum's planes: 0 outside, 1 inside, 2 across
static inline int fn_testSphere(const Struct_80093398& frustum, const RwSphere* sphere) {
    float radius = sphere->radius;
    int i = 6;
    bool crossing = false;
    while (i--) {
        const Struct_8000DCDC& plane = frustum.unk4[i];
        float d = plane.unk0.x * sphere->center.x + plane.unk0.y * sphere->center.y
                  + plane.unk0.z * sphere->center.z - plane.unkC;
        if (d < -radius) {
            return 0;
        }
        if (d < radius) {
            crossing = true;
        }
    }
    if (crossing) {
        return 2;
    }
    return 1;
}

// 0x80176670
// The render callback: while a frame's being put together, it culls the atomic, turns it to the
// camera if it faces it, and puts it in its pass instead of drawing it
extern "C" RpAtomic* fn_80176670(RpAtomic* atomic) {
    if ((atomic->object.object.flags & 4) == 0) {
        return atomic;
    }
    Struct_800AF0F4* data = fn_atomicData(atomic);
    if (!lbl_804E6A40) {
        return data->unk28(atomic);
    }
    if (lbl_804E6A3C->unkF4 != -1 && data->unk20 == lbl_804E6A3C->unkF4) {
        return atomic;
    }
    Struct_801755DC_ClumpData* clumpData =
        atomic->clump != 0 ? (Struct_801755DC_ClumpData*)((char*)atomic->clump + lbl_804E6944) : 0;
    Struct_801771E0* pass = lbl_804E6A3C->unk0[data->unk14];
    if (pass->unk8 == 0x30) {
        data->unk10 |= 1;
        data->unk10 &= ~0x100;
    } else {
        const RwSphere* sphere;
        if (fn_hasSphere(clumpData)) {
            sphere = clumpData->unk0;
        } else {
            sphere = RpAtomicGetWorldBoundingSphere(atomic);
        }
        // The sphere to cull the atomic by: its own, or one of the size it's been given
        const RwSphere* cull;
        if (RpPrtStdAtomicGetEmitter(atomic) != 0) {
            cull = sphere;
        } else if (data->unkC) {
            RwSphere* sized = &lbl_804C3198;
            sized->center = sphere->center;
            sized->radius = data->unkC;
            cull = sized;
        } else {
            cull = sphere;
        }
        if (lbl_804E6A3C->unkF0 != 0) {
            int seen = fn_testSphere(lbl_804E6A3C->unk54, cull);
            if (seen == 0) {
                lbl_804E6A38 = 0;
                return atomic;
            }
            if (seen == 2) {
                data->unk10 |= 1;
            } else {
                data->unk10 &= ~1;
            }
        } else {
            int seen = RwCameraFrustumTestSphere(lbl_804E6A3C->unk50, cull);
            if (seen == 0) {
                return atomic;
            }
            if (seen == 1) {
                data->unk10 |= 1;
            } else {
                data->unk10 &= ~1;
            }
        }
        lbl_804E6A38 = 1;
        if (lbl_804E6A3C->unkF8 != 0) {
            data->unk10 |= 0x100;
        } else {
            data->unk10 &= ~0x100;
        }
        // One that faces the camera has its frame turned, keeping its place (and its up, for one
        // that turns about it)
        if (data->unk10 & 2) {
            RwMatrixTag* camera = RwFrameGetLTM(static_cast<RwFrame*>(lbl_804E6A3C->unk50->object.object.parent));
            RwFrame* frame = static_cast<RwFrame*>(atomic->object.object.parent);
            RwMatrixTag* ltm = RwFrameGetLTM(frame);
            if (data->unk10 & 4) {
                RwMatrixTag m;
                m.pos = ltm->pos;
                RwV3dNormalize(&m.up, &ltm->up);
                m.at.x = camera->pos.x - m.pos.x;
                m.at.y = camera->pos.y - m.pos.y;
                m.at.z = camera->pos.z - m.pos.z;
                RwV3dNormalize(&m.at, &m.at);
                m.right.x = m.up.y * m.at.z - m.up.z * m.at.y;
                m.right.y = m.up.z * m.at.x - m.up.x * m.at.z;
                m.right.z = m.up.x * m.at.y - m.up.y * m.at.x;
                RwV3dNormalize(&m.right, &m.right);
                m.at.x = m.right.y * m.up.z - m.right.z * m.up.y;
                m.at.y = m.right.z * m.up.x - m.right.x * m.up.z;
                m.at.z = m.right.x * m.up.y - m.right.y * m.up.x;
                RwV3dNormalize(&m.at, &m.at);
                RwV3d at = ltm->at;
                RwV3dNormalize(&at, &at);
                if (m.at.x * at.x + m.at.y * at.y + m.at.z * at.z < 0.9999f) {
                    if (data->unk10 & 8) {
                        Struct_80007C74 scale;
                        fn_80094F10(ltm, &scale);
                        RwMatrixScale(&m, (RwV3d*)&scale, 1);
                    }
                    RwV3d up = frame->unk10.up;
                    RwV3d pos = frame->unk10.pos;
                    fn_800AD7AC(frame, &m, 0);
                    frame->unk10.pos = pos;
                    frame->unk10.up = up;
                    frame->unk10.flags &= ~0x20000;
                }
            } else {
                const RwV3d* eye = &camera->pos;
                const RwV3d* centre = &ltm->pos;
                RwV3d dir;
                dir.x = eye->x - centre->x;
                dir.y = eye->y - centre->y;
                dir.z = eye->z - centre->z;
                RwV3dNormalize(&dir, &dir);
                RwV3d at = ltm->at;
                RwV3dNormalize(&at, &at);
                if (dir.x * at.x + dir.y * at.y + dir.z * at.z <= 0.9999f) {
                    RwMatrixTag m;
                    fn_800AD910(&m, centre, eye, &camera->up);
                    if (data->unk8) {
                        RwV3d axis = {0.0f, 0.0f, 1.0f};
                        RwMatrixRotate(&m, &axis, 0.001f * (data->unk8 * lbl_804E6784), 1);
                    }
                    if (data->unk10 & 8) {
                        Struct_80007C74 scale;
                        fn_80094F10(ltm, &scale);
                        RwMatrixScale(&m, (RwV3d*)&scale, 1);
                    }
                    RwV3d pos = frame->unk10.pos;
                    fn_800AD7AC(frame, &m, 0);
                    frame->unk10.pos.x = pos.x;
                    frame->unk10.pos.y = pos.y;
                    frame->unk10.pos.z = pos.z;
                    frame->unk10.flags &= ~0x20000;
                }
            }
        }
    }
    data->unk1CAll = lbl_804E6A3C->unkD04[lbl_804E6A3C->unkD04.unk4 - 1].unk0;
    static_cast<Struct_80177750*>(pass)->fn_vt20(atomic);
    data->unk20 = lbl_804E6A3C->unkF4;
    return atomic;
}

// Fills in a screen vertex
static inline void fn_setVertex(Struct_800A14C0_Vertex2D* v, float x, float y, float z, unsigned char red,
                                unsigned char green, unsigned char blue, unsigned char alpha) {
    v->unk0 = x;
    v->unk4 = y;
    v->unk8 = z;
    v->unkC.red = red;
    v->unkC.green = green;
    v->unkC.blue = blue;
    v->unkC.alpha = alpha;
}

// Puts a vertex of the 2D pass on the screen, with its texture coordinates
static inline void fn_setVertex(Struct_800A14C0_Vertex2D* p, float x, float y, float z, float u, float v,
                                const RwRGBA& c) {
    p->unk0 = x;
    p->unk4 = y;
    p->unk8 = z;
    p->unk10 = u;
    p->unk14 = v;
    p->unkC = c;
}

// 0x80176D10
// Covers the screen with a colour, in the last 2D pass
void Struct_80175B84::fn_80176D10(const float* colour) {
    RwRGBA c;
    c.red = 255.0f * colour[0];
    c.green = 255.0f * colour[1];
    c.blue = 255.0f * colour[2];
    c.alpha = 255.0f * colour[3];
    float z = RwEngineInstance->unk18;
    float width = unk50->frameBuffer->width;
    float height = unk50->frameBuffer->width;
    Struct_80179030* pass = static_cast<Struct_80179030*>(unk0.unk0[11]);
    pass->fn_8017946C(1, 0);
    pass->fn_8017946C(10, 5);
    pass->fn_8017946C(0xB, 6);
    pass->fn_8017946C(0xC, 1);
    pass->fn_8017946C(8, 0);
    pass->fn_8017946C(6, 0);
    Struct_800A14C0_Vertex2D* v = pass->fn_801794F4(4, 4);
    fn_setVertex(&v[0], 0.0f, 0.0f, z, 0.0f, 0.0f, c);
    fn_setVertex(&v[1], width, 0.0f, z, 0.0f, 0.0f, c);
    fn_setVertex(&v[2], 0.0f, height, z, 0.0f, 0.0f, c);
    fn_setVertex(&v[3], width, height, z, 0.0f, 0.0f, c);
}

// 0x80176F04
// Draws black bars over and under a picture of the given aspect, leaving 16:9
void Struct_80175B84::fn_80176F04(float aspect) {
    float width = unk50->frameBuffer->width;
    float height = width / aspect;
    float bar = 0.5f * (height - width / 1.7777778f);
    float z = RwEngineInstance->unk18;
    Struct_80179030* pass = static_cast<Struct_80179030*>(unk0.unk0[11]);
    pass->fn_8017946C(0x14, 1);
    pass->fn_8017946C(1, 0);
    pass->fn_8017946C(0x1D, 8);

    Struct_800A14C0_Vertex2D* v = pass->fn_801794F4(5, 4);
    fn_setVertex(&v[0], 0.0f, 0.0f, z, 0, 0, 0, 255);
    fn_setVertex(&v[1], 0.0f, bar, z, 0, 0, 0, 255);
    fn_setVertex(&v[2], width, bar, z, 0, 0, 0, 255);
    fn_setVertex(&v[3], width, 0.0f, z, 0, 0, 0, 255);
    v = pass->fn_801794F4(5, 4);
    fn_setVertex(&v[0], 0.0f, height - bar, z, 0, 0, 0, 255);
    fn_setVertex(&v[1], 0.0f, height, z, 0, 0, 0, 255);
    fn_setVertex(&v[2], width, height, z, 0, 0, 0, 255);
    fn_setVertex(&v[3], width, height - bar, z, 0, 0, 0, 255);
}
