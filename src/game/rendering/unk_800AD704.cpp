// The file name is made up (the original's isn't known).
// RenderWare helpers: moving, transforming and aiming a frame, fitting a sphere round a clump's
// atomics, swapping a clump's frame, finding frames by the names in their user data (and a frame's or
// a material's name), the camera's depth nudge, fading an atomic and ordering two materials. The names
// are made up.
#include "game/rendering/unk_800AD704.h"
#include "game/effects/unk_800A6384.h"
#include "game/effects/unk_800A900C.h"
#include "game/rendering/unk_800AF0F4.h"
#include "game/rendering/unk_800AEF4C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/animation/unk_8037C768.h"
#include "engine/rendering/unk_803128D8.h"
#include "engine/rendering/unk_80355C78.h"
#include "engine/rendering/unk_803538F8.h"
#include "engine/objects/unk_803508D0.h"
#include "engine/rendering/unk_80342FBC.h"
#include <math.h>
#include <string.h>

struct RpUserDataArray;
struct RwCamera;
struct RpHAnimHierarchy;

// A key and what was found for it
struct Struct_800AE198_Search {
    /* 0x00 */ const char* unk0;
    /* 0x04 */ RwFrame* unk4;
};

extern "C" {
RwMatrixTag* RwMatrixInvert(RwMatrixTag* out, const RwMatrixTag* in);
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a, const RwMatrixTag* b);
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* out, const RwMatrixTag* in);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in, const RwMatrixTag* m);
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
int RpMaterialGetUserDataArrayCount(void* material);
RpUserDataArray* RpMaterialGetUserDataArray(void* material, int i);
const char* RpUserDataArrayGetName(RpUserDataArray* array);
int RpUserDataArrayGetNumElements(RpUserDataArray* array);
int RpUserDataArrayGetInt(RpUserDataArray* array, int i);
const char* RpUserDataArrayGetString(RpUserDataArray* array, int i);
// RenderWare's particle tank and emitters (see unk_800A900C.h)
// The material effects
int RpMatFXMaterialGetEffects(RpMaterial* material);
float RpMatFXMaterialGetEnvMapCoefficient(RpMaterial* material);
RwTexture* RpMatFXMaterialGetEnvMapTexture(RpMaterial* material);
int RpMatFXMaterialGetEnvMapFrameBufferAlpha(RpMaterial* material);
RwTexture* RpMatFXMaterialGetDualTexture(RpMaterial* material);
void RpMatFXMaterialGetDualBlendModes(RpMaterial* material, int* src, int* dst);
// How many animations of the texture coordinates a material has, and one of them
int RpMaterialUVAnimExists(RpMaterial* material);
RtAnimInterpolator* RpMaterialUVAnimGetInterpolator(RpMaterial* material, int i);
}

// RenderWare's particle emitters (the atomic's emitter and where a property is in it)
extern "C" {
Struct_80342E30* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);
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
    RwV3d* p = &frame->unk10.pos;
    RwFrame* parent = fn_parent(frame);
    RwMatrixTag* ltm;
    if (parent != 0 && !((ltm = RwFrameGetLTM(parent))->flags & 0x20000)) {
        RwMatrixTag inverse;
        RwMatrixInvert(&inverse, ltm);
        RwV3dTransformPoint(p, pos, &inverse);
    } else {
        p->x = pos->x;
        p->y = pos->y;
        p->z = pos->z;
        frame->unk10.flags &= ~0x20000;
    }
    RwFrameUpdateObjects(frame);
}

// 0x800AD7AC
// Transforms a frame by a matrix given in the world (in its parent's space if it has one)
RwFrame* fn_800AD7AC(RwFrame* frame, const RwMatrixTag* m, int combine) {
    RwFrame* parent = fn_parent(frame);
    RwMatrixTag* ltm;
    if (parent != 0 && !((ltm = RwFrameGetLTM(parent))->flags & 0x20000)) {
        RwMatrixTag world;
        if (combine == 2) {
            RwMatrixMultiply(&world, RwFrameGetLTM(frame), m);
        } else if (combine == 1) {
            RwMatrixMultiply(&world, m, RwFrameGetLTM(frame));
        } else if (combine == 0) {
            world = *m;
        }
        RwMatrixTag inverse;
        RwMatrixInvert(&inverse, ltm);
        RwMatrixTag local;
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
extern "C" void fn_800AD910(RwMatrixTag* m, const RwV3d* pos, const RwV3d* target, const RwV3d* up) {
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
    m->pos.x = pos->x;
    m->pos.y = pos->y;
    m->pos.z = pos->z;
    m->at.x = target->x - m->pos.x;
    m->at.y = target->y - m->pos.y;
    m->at.z = target->z - m->pos.z;
    RwV3dNormalize(&m->at, &m->at);
    m->right.x = up->y * m->at.z - up->z * m->at.y;
    m->right.y = up->z * m->at.x - up->x * m->at.z;
    m->right.z = up->x * m->at.y - up->y * m->at.x;
    RwV3dNormalize(&m->right, &m->right);
    m->up.x = m->at.y * m->right.z - m->at.z * m->right.y;
    m->up.y = m->at.z * m->right.x - m->at.x * m->right.z;
    m->up.z = m->at.x * m->right.y - m->at.y * m->right.x;
    RwV3dNormalize(&m->up, &m->up);
    RwMatrixOrthoNormalize(m, m);
}

// 0x800ADB1C
// Points a frame from a place at another
extern "C" void fn_800ADB1C(RwFrame* frame, const RwV3d* pos, const RwV3d* target, const RwV3d* up) {
    RwMatrixTag* m = &frame->unk10;
    fn_800AD910(m, pos, target, up);
    RwFrameUpdateObjects(frame);
}

// The middle of two numbers (this and the next one aren't in the game by themselves, only as part of
// the functions that use them; their names are ours)
static float fn_middle(float a, float b) {
    return (a + b) / 2.0f;
}

// Draws what follows a little nearer than it is
static void fn_nudgeDepth() {
    GXSetZScaleOffset(1.0f, -0.0001f);
}

// 0x800ADD1C
// Grows a sphere to take in an atomic's (the atomics of a clump are all given it)
static RpAtomic* fn_800ADD1C(RpAtomic* atomic, void* data) {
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
        sphere->radius = fn_middle(r0, dist + r1);
    }
    return atomic;
}

// 0x800ADF84
// Finds the sphere a clump's atomics fit in (0 if it has none)
RpClump* fn_800ADF84(RpClump* clump, RwSphere* sphere) {
    RwMatrixTag* ltm = RwFrameGetLTM(static_cast<RwFrame*>(clump->object.parent));
    sphere->center.x = ltm->pos.x;
    sphere->center.y = ltm->pos.y;
    sphere->center.z = ltm->pos.z;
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
    RwFrame* old = static_cast<RwFrame*>(clump->object.parent);
    RwFrameForAllChildren(old, fn_800AE008, frame);
    clump->object.parent = frame;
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
        if (array != 0 && strcmp("BoneID", RpUserDataArrayGetName(array)) == 0) {
            return RpUserDataArrayGetInt(array, 0);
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
        if (array != 0 && strcmp("name", RpUserDataArrayGetName(array)) == 0) {
            int n = RpUserDataArrayGetNumElements(array);
            for (int j = 0; j < n; j++) {
                if (strcmp(RpUserDataArrayGetString(array, j), search->unk0) == 0) {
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
    RwFrame* root = static_cast<RwFrame*>(((RpClump*)clump)->object.parent);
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
        if (array != 0 && strcmp("name", RpUserDataArrayGetName(array)) == 0) {
            RpUserDataArrayGetNumElements(array);
            return RpUserDataArrayGetString(array, 0);
        }
    }
    return "";
}

// 0x800AE4F8
// A material's name ("" if it has none)
const char* fn_800AE4F8(RpMaterial* material) {
    int count = RpMaterialGetUserDataArrayCount(material);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpMaterialGetUserDataArray(material, i);
        if (array != 0 && strcmp("name", RpUserDataArrayGetName(array)) == 0) {
            RpUserDataArrayGetNumElements(array);
            return RpUserDataArrayGetString(array, 0);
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
    fn_nudgeDepth();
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
    RwFrameForAllChildren(static_cast<RwFrame*>(clump->object.parent), fn_800AE60C, &h);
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
    atomic->geometry->flags |= 0x40;
    Struct_800AF0F4* d = fn_atomicData(atomic);
    if (!(d->unk10 & 0x4000)) {
        unsigned int& flags = fn_materialFlags(atomic->geometry->matList.materials[0]);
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
        Struct_80342E30* emitter = RpPrtStdAtomicGetEmitter(atomic);
        Struct_80342E30_PTank* tank = (Struct_80342E30_PTank*)((char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->unkC->unk10, 6));
        RpPTankLockStruct lock;
        RpPTankAtomicLock(tank->unk18, &lock, 2, 0xC0000000);
        unsigned int n = (*(RpPTankAtomicExtPrv**)((char*)tank->unk18 + _rpPTankAtomicDataOffset))->actPCount;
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
static inline const char* fn_textureName(RwTexture* texture) {
    return texture != 0 ? texture->name : "";
}

// What's in the key an animation is at (after the key's time)
static inline const unsigned char* fn_key(RtAnimInterpolator* interp) {
    return static_cast<const unsigned char*>(interp->pCurrentAnim->pFrames) + interp->currentAnimKeyFrameSize
           + sizeof(float);
}

// 0x800AE9F4
// Orders two materials by their texture, colour, surface, animations, effects and pipeline (0 if
// they're the same; strict also tells copies apart)
int fn_800AE9F4(RpMaterial* a, RpMaterial* b, unsigned char strict) {
    if (a == b) {
        return 0;
    }
    RwTexture* texA = a->texture;
    RwTexture* texB = b->texture;
    const char* nameA = fn_textureName(texA);
    const char* nameB = fn_textureName(texB);
    int r = stricmp(nameA, nameB);
    if (r != 0) {
        return r;
    }
    int red = a->color.red - b->color.red;
    if (labs(red) > 5) {
        return red;
    }
    int green = a->color.green - b->color.green;
    if (labs(green) > 5) {
        return green;
    }
    int blue = a->color.blue - b->color.blue;
    if (labs(blue) > 5) {
        return blue;
    }
    int alpha = a->color.alpha - b->color.alpha;
    if (labs(alpha) > 5) {
        return alpha;
    }
    float f = a->surfaceProps.diffuse - b->surfaceProps.diffuse;
    if (5.0f / 256.0f < fabsf(f)) {
        return (int)(255.0f * f);
    }
    f = a->surfaceProps.ambient - b->surfaceProps.ambient;
    if (5.0f / 256.0f < fabsf(f)) {
        return (int)(255.0f * f);
    }
    f = a->surfaceProps.specular - b->surfaceProps.specular;
    if (5.0f / 256.0f < fabsf(f)) {
        return (int)(255.0f * f);
    }
    // The animations of the texture coordinates
    int na = RpMaterialUVAnimExists(a);
    int nb = RpMaterialUVAnimExists(b);
    if (na != nb) {
        return na - nb;
    }
    if (na != 0 && nb != 0) {
        int k;
        for (int i = 0; i < 8; i++) {
            RtAnimInterpolator* ia = RpMaterialUVAnimGetInterpolator(a, i);
            RtAnimInterpolator* ib = RpMaterialUVAnimGetInterpolator(b, i);
            if (ia != 0 && ib != 0) {
                RtAnimAnimation* anima = ia->pCurrentAnim;
                RtAnimAnimation* animb = ib->pCurrentAnim;
                int typeA = anima->interpInfo->typeID;
                int typeB = animb->interpInfo->typeID;
                if (typeA != typeB) {
                    return typeA - typeB;
                }
                int keysA = anima->numFrames;
                int keysB = animb->numFrames;
                if (keysA != keysB) {
                    return keysA - keysB;
                }
                float timeA = anima->duration;
                float timeB = animb->duration;
                if (timeA != timeB) {
                    if (timeA < timeB) {
                        return -1;
                    }
                    return 1;
                }
                for (k = 0; k < ia->pCurrentAnim->numFrames; k++) {
                    int c = memcmp(fn_key(ia), fn_key(ib),
                                   ia->pCurrentAnim->interpInfo->animKeyFrameSize - 4);
                    if (c != 0) {
                        return c;
                    }
                }
            } else if (ia != 0 || ib != 0) {
                int d = ia != 0;
                d -= ib != 0;
                return d;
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
        RwTexture* ta = RpMatFXMaterialGetEnvMapTexture(a);
        RwTexture* tb = RpMatFXMaterialGetEnvMapTexture(b);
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
        RwTexture* ta = RpMatFXMaterialGetDualTexture(a);
        RwTexture* tb = RpMatFXMaterialGetDualTexture(b);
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
    void* pipeA = a->pipeline;
    void* pipeB = b->pipeline;
    if (pipeA != pipeB) {
        return (int)pipeA - (int)pipeB;
    }
    return 0;
}
