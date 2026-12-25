// The file name is made up (the original's isn't known).
// RenderWare helpers: moving, transforming and aiming a frame, fitting a sphere round a clump's
// atomics, swapping a clump's frame, finding frames by the names in their user data (and a frame's or
// a material's name), the camera's depth nudge, fading an atomic and ordering two materials. The names
// are made up.
// NON-MATCHING: 2 functions
#include "game/rendering/unk_800AD704.h"
#include "game/effects/unk_800A6384.h"
#include "game/effects/unk_800A900C.h"
#include "game/rendering/unk_800AF0F4.h"
#include "game/rendering/unk_800AEF4C.h"
#include "engine/objects/unk_80021BB0.h"
#include <math.h>
#include <string.h>

// RenderWare (only the parts used)
struct RpMaterial {
    /* 0x00 */ struct RpTexture* unk0;
    /* 0x04 */ unsigned char unk4[4];
    /* 0x08 */ void* unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
};
struct RpTexture {
    /* 0x00 */ int unk0[4];
    /* 0x10 */ char unk10[32];
};
struct RpGeometry {
    /* 0x00 */ int unk0[2];
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ int unkC[5];
    /* 0x20 */ RpMaterial** unk20;
};
struct RpAtomic {
    /* 0x00 */ int unk0[6];
    /* 0x18 */ RpGeometry* unk18;
};
struct RpClump {
    /* 0x00 */ int unk0;
    /* 0x04 */ RwFrame* unk4;
};
struct RpUserDataArray;
struct RwCamera;
struct RpHAnimHierarchy;

// A key and what was found for it
struct Struct_800AE198_Search {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ RwFrame* unk4;
};

// An atomic's colour as RenderWare's particle tank keeps it
struct RpPTankData {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
};

extern "C" {
RwMatrix* RwMatrixInvert(RwMatrix* out, const RwMatrix* in);
RwMatrix* RwMatrixMultiply(RwMatrix* out, const RwMatrix* a, const RwMatrix* b);
RwMatrix* RwMatrixOrthoNormalize(RwMatrix* out, const RwMatrix* in);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in, const RwMatrix* m);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwFrame* RwFrameForAllChildren(RwFrame* frame, RwFrame* (*cb)(RwFrame* frame, void* data), void* data);
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RwFrame* RwFrameRemoveChild(RwFrame* frame);
// Calls cb for each object on a frame (and the frames under it)
RwFrame* fn_8030E62C(RwFrame* frame, void* (*cb)(void* object, void* data), void* data);
void* _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
const RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
void GXSetZScaleOffset(float scale, float offset);
// The user data an object has (a frame's, a material's: the library's symbols are named for the
// geometry's and file functions, see the notes). Each array has a name and elements.
int RpGeometryGetUserDataArrayCount(void* object);
RpUserDataArray* RpGeometryGetUserDataArray(void* object, int i);
int RwFwrite(void* material);
RpUserDataArray* RwFeof(void* material, int i);
const char* RwFtell(RpUserDataArray* array);
int fn_8034E908(RpUserDataArray* array);
int fn_8034E910(RpUserDataArray* array, int i);
const char* fn_8034E920(RpUserDataArray* array, int i);
// RenderWare's particle tank and emitters (see unk_800A900C.h)
// The material effects
int RpMatFXMaterialGetEffects(RpMaterial* material);
float RpMatFXMaterialGetEnvMapCoefficient(RpMaterial* material);
RpTexture* RpMatFXMaterialGetEnvMapTexture(RpMaterial* material);
int RpMatFXMaterialGetEnvMapFrameBufferAlpha(RpMaterial* material);
RpTexture* RpMatFXMaterialGetDualTexture(RpMaterial* material);
void RpMatFXMaterialGetDualBlendModes(RpMaterial* material, int* src, int* dst);
// How many animations of the texture coordinates a material has, and one of them
int fn_803505A0(RpMaterial* material);
struct Struct_803505A0_Interp* fn_80350588(RpMaterial* material, int i);
}

// A texture coordinate animation: its animation, and where it is in it
struct Struct_803505A0_Info {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    // How many bytes a key takes
    /* 0x08 */ int unk8;
};
struct Struct_803505A0_Anim {
    /* 0x00 */ Struct_803505A0_Info* unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ unsigned char* unk10;
};
struct Struct_803505A0_Interp {
    /* 0x00 */ Struct_803505A0_Anim* unk0;
    /* 0x04 */ int unk4[9];
    /* 0x28 */ int unk28;
};

// RenderWare's particle emitters (the atomic's emitter and where a property is in it)
extern "C" {
RpPrtStdEmitter* fn_80342E30(RpAtomic* atomic);
bool RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);
extern int _rpPTankAtomicDataOffset;
}

// The way up a frame is aimed with when none is given
static RwV3d lbl_804C0FA0;

static inline RwFrame* fn_parent(RwFrame* frame) {
    return (RwFrame*)frame->unk0[1];
}

// 0x800AD704
// Moves a frame to a place given in the world (a place in its parent's space if it has one)
void fn_800AD704(RwFrame* frame, const RwV3d* pos) {
    RwV3d* p = &frame->unk10.unk30;
    RwFrame* parent = fn_parent(frame);
    RwMatrix* ltm;
    if (parent != 0 && !((ltm = RwFrameGetLTM(parent))->unkC & 0x20000)) {
        RwMatrix inverse;
        RwMatrixInvert(&inverse, ltm);
        RwV3dTransformPoint(p, pos, &inverse);
    } else {
        p->x = pos->x;
        p->y = pos->y;
        p->z = pos->z;
        frame->unk10.unkC &= ~0x20000;
    }
    RwFrameUpdateObjects(frame);
}

// 0x800AD7AC
// Transforms a frame by a matrix given in the world (in its parent's space if it has one)
RwFrame* fn_800AD7AC(RwFrame* frame, const RwMatrix* m, int combine) {
    RwFrame* parent = fn_parent(frame);
    RwMatrix* ltm;
    if (parent != 0 && !((ltm = RwFrameGetLTM(parent))->unkC & 0x20000)) {
        RwMatrix world;
        if (combine == 2) {
            RwMatrixMultiply(&world, RwFrameGetLTM(frame), m);
        } else if (combine == 1) {
            RwMatrixMultiply(&world, m, RwFrameGetLTM(frame));
        } else if (combine == 0) {
            world = *m;
        }
        RwMatrix inverse;
        RwMatrixInvert(&inverse, ltm);
        RwMatrix local;
        RwMatrixMultiply(&local, &world, &inverse);
        RwFrameTransform(frame, &local, 0);
    } else {
        RwFrameTransform(frame, m, combine);
    }
    return frame;
}

static inline float fn_dot(const RwV3d& a, const RwV3d& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 0x800AD910
// Points a matrix from a place at another (the way up is the world's if none is given)
extern "C" void fn_800AD910(RwMatrix* m, const RwV3d* pos, const RwV3d* target, const RwV3d* up) {
    if (up == 0) {
        up = &lbl_804C0FA0;
        RwV3d dir;
        dir.x = target->x - pos->x;
        dir.y = target->y - pos->y;
        dir.z = target->z - pos->z;
        RwV3dNormalize(&dir, &dir);
        lbl_804C0FA0.x = 0.0f;
        lbl_804C0FA0.y = 1.0f;
        lbl_804C0FA0.z = 0.0f;
        // Looking straight up or down: lean the way up
        if (fabsf(fn_dot(dir, lbl_804C0FA0)) > 0.9f) {
            lbl_804C0FA0.x = 0.0f;
            lbl_804C0FA0.y = 0.0f;
            lbl_804C0FA0.z = 0.1f;
        }
    }
    m->unk30.x = pos->x;
    m->unk30.y = pos->y;
    m->unk30.z = pos->z;
    m->unk20.x = target->x - m->unk30.x;
    m->unk20.y = target->y - m->unk30.y;
    m->unk20.z = target->z - m->unk30.z;
    RwV3dNormalize(&m->unk20, &m->unk20);
    m->unk0.x = up->y * m->unk20.z - up->z * m->unk20.y;
    m->unk0.y = up->z * m->unk20.x - up->x * m->unk20.z;
    m->unk0.z = up->x * m->unk20.y - up->y * m->unk20.x;
    RwV3dNormalize(&m->unk0, &m->unk0);
    m->unk10.x = m->unk20.y * m->unk0.z - m->unk20.z * m->unk0.y;
    m->unk10.y = m->unk20.z * m->unk0.x - m->unk20.x * m->unk0.z;
    m->unk10.z = m->unk20.x * m->unk0.y - m->unk20.y * m->unk0.x;
    RwV3dNormalize(&m->unk10, &m->unk10);
    RwMatrixOrthoNormalize(m, m);
}

// 0x800ADB1C
// Points a frame from a place at another
extern "C" void fn_800ADB1C(RwFrame* frame, const RwV3d* pos, const RwV3d* target, const RwV3d* up) {
    RwMatrix* m = &frame->unk10;
    fn_800AD910(m, pos, target, up);
    RwFrameUpdateObjects(frame);
}

// 0x800ADD1C
// Grows a sphere to take in an atomic's (the atomics of a clump are all given it)
static RpAtomic* fn_800ADD1C(RpAtomic* atomic, void* data) {
    // NON-MATCHING: first draft
    RwSphere* sphere = (RwSphere*)data;
    const RwSphere* other = RpAtomicGetWorldBoundingSphere(atomic);
    if (sphere->radius == 0.0f) {
        *sphere = *other;
        return atomic;
    }
    RwV3d c0 = sphere->center;
    RwV3d c1 = other->center;
    float r0 = sphere->radius;
    float r1 = other->radius;
    float dr = r1 - r0;
    RwV3d d;
    d.x = c0.x - c1.x;
    d.y = c0.y - c1.y;
    d.z = c0.z - c1.z;
    float distSq = d.x * d.x + d.y * d.y + d.z * d.z;
    if (dr * dr >= distSq) {
        // One sphere holds the other
        if (dr >= 0.0f) {
            sphere->center = c1;
            sphere->radius = r1;
        } else {
            sphere->center = c0;
            sphere->radius = r0;
        }
    } else {
        float dist = sqrtf(distSq);
        float t = (dist + dr) / (2.0f * dist);
        sphere->center.x = d.x * t;
        sphere->center.y = d.y * t;
        sphere->center.z = d.z * t;
        sphere->center.x = c0.x - sphere->center.x;
        sphere->center.y = c0.y - sphere->center.y;
        sphere->center.z = c0.z - sphere->center.z;
        sphere->radius = (r0 + (dist + r1)) * 0.5f;
    }
    return atomic;
}

// 0x800ADF84
// Finds the sphere a clump's atomics fit in (0 if it has none)
RpClump* fn_800ADF84(RpClump* clump, RwSphere* sphere) {
    RwMatrix* ltm = RwFrameGetLTM(clump->unk4);
    sphere->center.x = ltm->unk30.x;
    sphere->center.y = ltm->unk30.y;
    sphere->center.z = ltm->unk30.z;
    sphere->radius = 0.0f;
    if (RpClumpForAllAtomics(clump, fn_800ADD1C, sphere) != 0) {
        return clump;
    }
    return 0;
}

// 0x800AE008
// Moves a frame from one parent to another
static RwFrame* fn_800AE008(RwFrame* child, void* parent) {
    RwFrameRemoveChild(child);
    RwFrameAddChild((RwFrame*)parent, child);
    return child;
}

// The two frames fn_800AE094 swaps
struct Struct_800AE050_Swap {
    /* 0x00 */ RwFrame* unk0;
    /* 0x04 */ RwFrame* unk4;
};

// 0x800AE050
// Puts an object that was on the old frame on the new one
static void* fn_800AE050(void* object, void* data) {
    Struct_800AE050_Swap* swap = (Struct_800AE050_Swap*)data;
    if (((RwFrame**)object)[1] == swap->unk0) {
        _rwObjectHasFrameSetFrame(object, swap->unk4);
    }
    return object;
}

// 0x800AE094
// Swaps a clump's frame for another (what hung on the old one hangs on the new one), and gives the old
RwFrame* fn_800AE094(RpClump* clump, RwFrame* frame) {
    RwFrame* old = clump->unk4;
    RwFrameForAllChildren(old, fn_800AE008, frame);
    clump->unk4 = frame;
    Struct_800AE050_Swap swap;
    swap.unk0 = old;
    swap.unk4 = frame;
    fn_8030E62C(old, fn_800AE050, &swap);
    return old;
}

// 0x800AE10C
// The bone number a frame has (-1 if it has none)
int fn_800AE10C(void* bone) {
    int count = RpGeometryGetUserDataArrayCount(bone);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpGeometryGetUserDataArray(bone, i);
        if (array != 0 && strcmp("BoneID", RwFtell(array)) == 0) {
            return fn_8034E910(array, 0);
        }
    }
    return -1;
}

// 0x800AE198
// Looks for a frame whose name is the key (the frame is told to stop if it's found)
static RwFrame* fn_800AE198(RwFrame* frame, Struct_800AE198_Search* search) {
    int count = RpGeometryGetUserDataArrayCount(frame);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpGeometryGetUserDataArray(frame, i);
        if (array != 0 && strcmp("name", RwFtell(array)) == 0) {
            int n = fn_8034E908(array);
            for (int j = 0; j < n; j++) {
                if (strcmp(fn_8034E920(array, j), search->unk0) == 0) {
                    search->unk4 = frame;
                    return 0;
                }
            }
        }
    }
    RwFrameForAllChildren(frame, (RwFrame* (*)(RwFrame*, void*))fn_800AE198, search);
    if (search->unk4 != 0) {
        return 0;
    }
    return frame;
}

// 0x800AE288
// Finds the frame with a name among a frame and the frames under it
RwFrame* fn_800AE288(RwFrame* frame, const char* name) {
    Struct_800AE198_Search search;
    search.unk0 = name;
    search.unk4 = 0;
    fn_800AE198(frame, &search);
    return search.unk4;
}

// 0x800AE368
// Finds the frame with a name in a clump (0 if there isn't one)
void* fn_800AE368(void* clump, const char* name) {
    RwFrame* root = ((RpClump*)clump)->unk4;
    if (root != 0) {
        return fn_800AE288(root, name);
    }
    return 0;
}

// 0x800AE45C
// A frame's name ("" if it has none)
const char* fn_800AE45C(RwFrame* frame) {
    int count = RpGeometryGetUserDataArrayCount(frame);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpGeometryGetUserDataArray(frame, i);
        if (array != 0 && strcmp("name", RwFtell(array)) == 0) {
            fn_8034E908(array);
            return fn_8034E920(array, 0);
        }
    }
    return "";
}

// 0x800AE4F8
// A material's name ("" if it has none)
const char* fn_800AE4F8(RpMaterial* material) {
    int count = RwFwrite(material);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RwFeof(material, i);
        if (array != 0 && strcmp("name", RwFtell(array)) == 0) {
            fn_8034E908(array);
            return fn_8034E920(array, 0);
        }
    }
    return "";
}

// 0x800AE594
// Ends a camera's update and puts the depth back
RwCamera* fn_800AE594(RwCamera* camera) {
    RwCameraEndUpdate(camera);
    GXSetZScaleOffset(1.0f, 0.0f);
    return camera;
}

// 0x800AE5D0
// Starts a camera's update with the depth nudged forward
void fn_800AE5D0(RwCamera* camera) {
    GXSetZScaleOffset(1.0f, -0.0001f);
    RwCameraBeginUpdate(camera);
}

// 0x800AE60C
// Finds the hierarchy of the first frame that has one (it's told to stop then)
static RwFrame* fn_800AE60C(RwFrame* frame, void* data) {
    RpHAnimHierarchy* h = RpHAnimFrameGetHierarchy(frame);
    if (h == 0) {
        RwFrameForAllChildren(frame, fn_800AE60C, data);
        return frame;
    }
    *(RpHAnimHierarchy**)data = h;
    return 0;
}

// 0x800AE670
// The hierarchy a clump's frames have
RpHAnimHierarchy* fn_800AE670(RpClump* clump) {
    RpHAnimHierarchy* h = 0;
    RwFrameForAllChildren(clump->unk4, fn_800AE60C, &h);
    return h;
}

// A material's flags (all at once: Struct_800AF790 names them)
static inline unsigned int& fn_materialFlags(RpMaterial* material) {
    return *(unsigned int*)((char*)material + lbl_804E6948);
}

// 0x800AE6AC
// Dims an atomic: rgba is the colour it fades to (it's not faded if it's 0)
RpAtomic* fn_800AE6AC(RpAtomic* atomic, void* data) {
    const unsigned char* rgba = (const unsigned char*)data;
    atomic->unk18->unk8 |= 0x40;
    Struct_800AF0F4* d = fn_atomicData(atomic);
    if (!(d->unk10 & 0x4000)) {
        unsigned int& flags = fn_materialFlags(atomic->unk18->unk20[0]);
        if (rgba != 0) {
            d->unk10 |= 0x40;
            d->unk18 = rgba[0];
            d->unk19 = rgba[1];
            d->unk1A = rgba[2];
            d->unk1B = rgba[3];
            if (d->unk1B != 0xFF) {
                if (d->unk15 == 0xFF) {
                    d->unk15 = d->unk14;
                }
                d->unk14 = 7;
                unsigned int old = flags;
                flags = (old & 0xFFFF87FF) | 0x4000;
                flags = (flags & 0xFFFFFF87) | 0x28;
                flags = (flags & 0xFFFFF87F) | 0x300;
                d->unk24 = flags;
                flags = old;
                d->unk10 |= 0x80;
            } else {
                d->unk10 &= ~0x80;
                if (d->unk15 != 0xFF) {
                    d->unk14 = d->unk15;
                    d->unk15 = 0xFF;
                }
            }
        } else {
            d->unk10 &= ~0xC0;
            if (d->unk15 != 0xFF) {
                d->unk14 = d->unk15;
                d->unk15 = 0xFF;
            }
        }
    } else {
        // The particle tank keeps each particle's colour
        RpPrtStdEmitter* emitter = fn_80342E30(atomic);
        RpPrtStdEmitterPTank* tank = (RpPrtStdEmitterPTank*)((char*)emitter + fn_8033E8E8(emitter->unkC->unk10, 6));
        RpPTankLockStruct lock;
        RpPTankAtomicLock(tank->unk18, &lock, 2, 0xC0000000);
        unsigned int n = (*(RpPTankData**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->unk4;
        unsigned char* p = lock.data;
        int stride = lock.stride;
        if (stride != 0) {
            for (unsigned int i = 0; i < n; i++) {
                p[0] = rgba[0];
                p[1] = rgba[1];
                p[2] = rgba[2];
                p[3] = rgba[3];
                p += stride;
            }
        }
        RpPTankAtomicUnlock(tank->unk18);
    }
    return atomic;
}

// A texture's name ("" if there's no texture)
static inline const char* fn_textureName(RpTexture* texture) {
    return texture != 0 ? texture->unk10 : "";
}

// What's in the key an animation is at (after the key's time)
static inline const unsigned char* fn_key(const Struct_803505A0_Interp* interp) {
    return interp->unk0->unk10 + interp->unk28 + sizeof(float);
}

// 0x800AE9F4
// Orders two materials by their texture, colour, surface, animations, effects and pipeline (0 if
// they're the same; strict also tells copies apart)
int fn_800AE9F4(RpMaterial* a, RpMaterial* b, unsigned char strict) {
    // NON-MATCHING: first draft
    if (a == b) {
        return 0;
    }
    RpTexture* texA = a->unk0;
    RpTexture* texB = b->unk0;
    const char* nameA = fn_textureName(texA);
    const char* nameB = fn_textureName(texB);
    int r = stricmp(nameA, nameB);
    if (r != 0) {
        return r;
    }
    int red = a->unk4[0] - b->unk4[0];
    if (labs(red) > 5) {
        return red;
    }
    int green = a->unk4[1] - b->unk4[1];
    if (labs(green) > 5) {
        return green;
    }
    int blue = a->unk4[2] - b->unk4[2];
    if (labs(blue) > 5) {
        return blue;
    }
    int alpha = a->unk4[3] - b->unk4[3];
    if (labs(alpha) > 5) {
        return alpha;
    }
    float f = a->unk14 - b->unk14;
    if (5.0f / 256.0f < fabsf(f)) {
        return (int)(255.0f * f);
    }
    f = a->unkC - b->unkC;
    if (5.0f / 256.0f < fabsf(f)) {
        return (int)(255.0f * f);
    }
    f = a->unk10 - b->unk10;
    if (5.0f / 256.0f < fabsf(f)) {
        return (int)(255.0f * f);
    }
    // The animations of the texture coordinates
    int na = fn_803505A0(a);
    int nb = fn_803505A0(b);
    if (na != nb) {
        return na - nb;
    }
    if (na != 0 && nb != 0) {
        for (int i = 0; i < 8; i++) {
            Struct_803505A0_Interp* ia = fn_80350588(a, i);
            Struct_803505A0_Interp* ib = fn_80350588(b, i);
            if (ia != 0 && ib != 0) {
                Struct_803505A0_Anim* anima = ia->unk0;
                Struct_803505A0_Anim* animb = ib->unk0;
                int typeA = anima->unk0->unk0;
                int typeB = animb->unk0->unk0;
                if (typeA != typeB) {
                    return typeA - typeB;
                }
                int keysA = anima->unk4;
                int keysB = animb->unk4;
                if (keysA != keysB) {
                    return keysA - keysB;
                }
                float timeA = anima->unkC;
                float timeB = animb->unkC;
                if (timeA != timeB) {
                    if (timeA < timeB) {
                        return -1;
                    }
                    return 1;
                }
                for (int k = 0; k < ia->unk0->unk4; k++) {
                    int c = memcmp(fn_key(ia), fn_key(ib),
                                   ia->unk0->unk0->unk8 - 4);
                    if (c != 0) {
                        return c;
                    }
                }
            } else if (ia != 0 || ib != 0) {
                int hasA = ia != 0;
                int hasB = ib != 0;
                return hasA - hasB;
            }
        }
    }
    int c = fn_800AF9C8(fn_materialData(a), fn_materialData(b));
    if (c != 0) {
        return c;
    }
    int effects = RpMatFXMaterialGetEffects(a);
    int effectsB = RpMatFXMaterialGetEffects(b);
    if (effects != effectsB) {
        return effects - effectsB;
    }
    switch (effects) {
    case 0:
    case 1:
        break;
    case 2: {
        float coefA = RpMatFXMaterialGetEnvMapCoefficient(a);
        float coefB = RpMatFXMaterialGetEnvMapCoefficient(b);
        f = coefA - coefB;
        if (0.1f < fabsf(f)) {
            return (int)(255.0f * f);
        }
        RpTexture* ta = RpMatFXMaterialGetEnvMapTexture(a);
        RpTexture* tb = RpMatFXMaterialGetEnvMapTexture(b);
        const char* nameA = fn_textureName(ta);
        const char* nameB = fn_textureName(tb);
        int c = stricmp(nameA, nameB);
        if (c != 0) {
            return c;
        }
        int alphaA = RpMatFXMaterialGetEnvMapFrameBufferAlpha(a);
        int alphaB = RpMatFXMaterialGetEnvMapFrameBufferAlpha(b);
        if (alphaA != alphaB) {
            return alphaA - alphaB;
        }
        if (strict != 0) {
            return (int)a - (int)b;
        }
        break;
    }
    case 4:
    case 6: {
        RpTexture* ta = RpMatFXMaterialGetDualTexture(a);
        RpTexture* tb = RpMatFXMaterialGetDualTexture(b);
        const char* nameA = fn_textureName(ta);
        const char* nameB = fn_textureName(tb);
        int c = stricmp(nameA, nameB);
        if (c != 0) {
            return c;
        }
        int srcA, dstA, srcB, dstB;
        RpMatFXMaterialGetDualBlendModes(a, &srcA, &dstA);
        RpMatFXMaterialGetDualBlendModes(b, &srcB, &dstB);
        if (srcA != srcB) {
            return srcA - srcB;
        }
        if (dstA != dstB) {
            return dstA - dstB;
        }
        if (strict != 0) {
            return (int)a - (int)b;
        }
        break;
    }
    }
    void* pipeA = a->unk8;
    void* pipeB = b->unk8;
    if (pipeA != pipeB) {
        return (int)pipeA - (int)pipeB;
    }
    return 0;
}
