// The file name is made up (the original's isn't known).
// RenderWare helpers: moving and aiming frames, clump bounds, finding frames by name, the depth
// nudge, tinting atomics and ordering materials. The names are made up; unknown things keep their
// address names.
#include "game/rendering/RenderWareUtil.h"
#include "game/effects/FxMesh.h"
#include "game/effects/ParticleTrail.h"
#include "game/rendering/PluginData.h"
#include "game/rendering/GamePlugins.h"
#include "engine/objects/GameObject.h"
#include "engine/animation/RtAnimTypes.h"
#include "engine/rendering/RwTexture.h"
#include "engine/rendering/RwMaterial.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"
#include "engine/rendering/RwPTank.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

struct RpUserDataArray;
struct RwCamera;
struct RpHAnimHierarchy;

struct FrameSearch {
    /* 0x00 */ const char* m_name;
    /* 0x04 */ RwFrame* m_frame;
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
// Calls cb for each object on a frame
RwFrame* fn_8030E62C(RwFrame* frame, void* (*cb)(void* object, void* data), void* data);
void* _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
const RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
void GXSetZScaleOffset(float scale, float offset);
// User data arrays; the RpGeometry ones are used on frames too
int RpGeometryGetUserDataArrayCount(void* object);
RpUserDataArray* RpGeometryGetUserDataArray(void* object, int i);
int RpMaterialGetUserDataArrayCount(void* material);
RpUserDataArray* RpMaterialGetUserDataArray(void* material, int i);
const char* RpUserDataArrayGetName(RpUserDataArray* array);
int RpUserDataArrayGetNumElements(RpUserDataArray* array);
int RpUserDataArrayGetInt(RpUserDataArray* array, int i);
const char* RpUserDataArrayGetString(RpUserDataArray* array, int i);
int RpMatFXMaterialGetEffects(RpMaterial* material);
float RpMatFXMaterialGetEnvMapCoefficient(RpMaterial* material);
RwTexture* RpMatFXMaterialGetEnvMapTexture(RpMaterial* material);
int RpMatFXMaterialGetEnvMapFrameBufferAlpha(RpMaterial* material);
RwTexture* RpMatFXMaterialGetDualTexture(RpMaterial* material);
void RpMatFXMaterialGetDualBlendModes(RpMaterial* material, int* src, int* dst);
int RpMaterialUVAnimExists(RpMaterial* material);
RtAnimInterpolator* RpMaterialUVAnimGetInterpolator(RpMaterial* material, int i);
}

extern "C" {
ParticleEmitter* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);
bool RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);
extern int _rpPTankAtomicDataOffset;
}

// The up direction used when none is given
static RwV3d s_lookAtUp;

static inline RwFrame* GetFrameParent(RwFrame* a_frame) {
    return a_frame->parent;
}

// 0x800AD704
void SetFramePosition(RwFrame* a_frame, const RwV3d* a_position) {
    RwV3d* local = &a_frame->modelling.pos;
    RwFrame* parent = GetFrameParent(a_frame);
    RwMatrixTag* ltm;
    if (parent != 0 && !((ltm = RwFrameGetLTM(parent))->flags & MATRIX_IDENTITY)) {
        RwMatrixTag inverse;
        RwMatrixInvert(&inverse, ltm);
        RwV3dTransformPoint(local, a_position, &inverse);
    } else {
        local->x = a_position->x;
        local->y = a_position->y;
        local->z = a_position->z;
        a_frame->modelling.flags &= ~MATRIX_IDENTITY;
    }
    RwFrameUpdateObjects(a_frame);
}

// 0x800AD7AC
RwFrame* TransformFrame(RwFrame* a_frame, const RwMatrixTag* a_matrix, int a_combine) {
    RwFrame* parent = GetFrameParent(a_frame);
    RwMatrixTag* ltm;
    if (parent != 0 && !((ltm = RwFrameGetLTM(parent))->flags & MATRIX_IDENTITY)) {
        RwMatrixTag world;
#if AVOID_UB
        // another combine type would leave it unset: the frame then stays where it is
        world = *RwFrameGetLTM(a_frame);
#endif
        if (a_combine == 2) {
            RwMatrixMultiply(&world, RwFrameGetLTM(a_frame), a_matrix);
        } else if (a_combine == 1) {
            RwMatrixMultiply(&world, a_matrix, RwFrameGetLTM(a_frame));
        } else if (a_combine == 0) {
            world = *a_matrix;
        }
        RwMatrixTag inverse;
        RwMatrixInvert(&inverse, ltm);
        RwMatrixTag local;
        RwMatrixMultiply(&local, &world, &inverse);
        RwFrameTransform(a_frame, &local, 0);
    } else {
        RwFrameTransform(a_frame, a_matrix, a_combine);
    }
    return a_frame;
}

static inline float Dot(const RwV3d& a_first, const RwV3d& a_second) {
    return a_first.x * a_second.x + a_first.y * a_second.y + a_first.z * a_second.z;
}

// 0x800AD910
extern "C" void AimMatrix(RwMatrixTag* a_matrix, const RwV3d* a_position, const RwV3d* a_target, const RwV3d* a_up) {
    if (a_up == 0) {
        a_up = &s_lookAtUp;
        RwV3d direction;
        direction.x = a_target->x - a_position->x;
        direction.y = a_target->y - a_position->y;
        direction.z = a_target->z - a_position->z;
        RwV3dNormalize(&direction, &direction);
        s_lookAtUp.x = 0.0f;
        s_lookAtUp.y = 1.0f;
        s_lookAtUp.z = 0.0f;
        // Looking nearly straight up or down: use another up
        if (fabsf(Dot(direction, s_lookAtUp)) > 0.9f) {
            s_lookAtUp.x = 0.0f;
            s_lookAtUp.y = 0.0f;
            s_lookAtUp.z = 0.1f;
        }
    }
    a_matrix->pos.x = a_position->x;
    a_matrix->pos.y = a_position->y;
    a_matrix->pos.z = a_position->z;
    a_matrix->at.x = a_target->x - a_matrix->pos.x;
    a_matrix->at.y = a_target->y - a_matrix->pos.y;
    a_matrix->at.z = a_target->z - a_matrix->pos.z;
    RwV3dNormalize(&a_matrix->at, &a_matrix->at);
    a_matrix->right.x = a_up->y * a_matrix->at.z - a_up->z * a_matrix->at.y;
    a_matrix->right.y = a_up->z * a_matrix->at.x - a_up->x * a_matrix->at.z;
    a_matrix->right.z = a_up->x * a_matrix->at.y - a_up->y * a_matrix->at.x;
    RwV3dNormalize(&a_matrix->right, &a_matrix->right);
    a_matrix->up.x = a_matrix->at.y * a_matrix->right.z - a_matrix->at.z * a_matrix->right.y;
    a_matrix->up.y = a_matrix->at.z * a_matrix->right.x - a_matrix->at.x * a_matrix->right.z;
    a_matrix->up.z = a_matrix->at.x * a_matrix->right.y - a_matrix->at.y * a_matrix->right.x;
    RwV3dNormalize(&a_matrix->up, &a_matrix->up);
    RwMatrixOrthoNormalize(a_matrix, a_matrix);
}

// 0x800ADB1C
extern "C" void AimFrame(RwFrame* a_frame, const RwV3d* a_position, const RwV3d* a_target, const RwV3d* a_up) {
    RwMatrixTag* matrix = &a_frame->modelling;
    AimMatrix(matrix, a_position, a_target, a_up);
    RwFrameUpdateObjects(a_frame);
}

static float Midpoint(float a_first, float a_second) {
    return (a_first + a_second) / 2.0f;
}

// Draws what follows slightly nearer to the camera
static void NudgeDepth() {
    GXSetZScaleOffset(1.0f, -0.0001f);
}

// 0x800ADD1C
// Grows a sphere to take in an atomic's
static RpAtomic* GrowSphere(RpAtomic* a_atomic, void* a_data) {
    RwSphere* sphere = (RwSphere*)a_data;
    const RwSphere* otherSphere = RpAtomicGetWorldBoundingSphere(a_atomic);
    if (sphere->radius == 0.0f) {
        *sphere = *otherSphere;
        return a_atomic;
    }
    RwV3d center = sphere->center;
    RwV3d otherCenter = otherSphere->center;
    float radius = sphere->radius;
    float otherRadius = otherSphere->radius;
    float radiusDiff = otherRadius - radius;
    RwV3d offset;
    offset.x = center.x - otherCenter.x;
    offset.y = center.y - otherCenter.y;
    offset.z = center.z - otherCenter.z;
    float distSq = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
    if (radiusDiff * radiusDiff >= distSq) {
        // One sphere contains the other
        if (radiusDiff >= 0.0f) {
            sphere->center = otherCenter;
            sphere->radius = otherRadius;
        } else {
            sphere->center = center;
            sphere->radius = radius;
        }
    } else {
        float dist = sqrtf(distSq);
        float fraction = (dist + radiusDiff) / (2.0f * dist);
        sphere->center.x = offset.x * fraction;
        sphere->center.y = offset.y * fraction;
        sphere->center.z = offset.z * fraction;
        sphere->center.x = center.x - sphere->center.x;
        sphere->center.y = center.y - sphere->center.y;
        sphere->center.z = center.z - sphere->center.z;
        sphere->radius = Midpoint(radius, dist + otherRadius);
    }
    return a_atomic;
}

// 0x800ADF84
// The sphere around a clump's atomics (returns NULL if that fails)
RpClump* GetClumpBoundingSphere(RpClump* a_clump, RwSphere* a_sphere) {
    RwMatrixTag* ltm = RwFrameGetLTM(static_cast<RwFrame*>(a_clump->object.parent));
    a_sphere->center.x = ltm->pos.x;
    a_sphere->center.y = ltm->pos.y;
    a_sphere->center.z = ltm->pos.z;
    a_sphere->radius = 0.0f;
    if (RpClumpForAllAtomics(a_clump, GrowSphere, a_sphere) != 0) {
        return a_clump;
    }
    return 0;
}

// 0x800AE008
static RwFrame* MoveChild(RwFrame* a_child, void* a_parent) {
    RwFrameRemoveChild(a_child);
    RwFrameAddChild((RwFrame*)a_parent, a_child);
    return a_child;
}

struct FrameSwap {
    /* 0x00 */ RwFrame* m_oldFrame;
    /* 0x04 */ RwFrame* m_newFrame;
};

// 0x800AE050
static void* MoveObjectToFrame(void* a_object, void* a_data) {
    FrameSwap* swap = (FrameSwap*)a_data;
    if (((RwFrame**)a_object)[1] == swap->m_oldFrame) {
        _rwObjectHasFrameSetFrame(a_object, swap->m_newFrame);
    }
    return a_object;
}

// 0x800AE094
// Gives a clump another frame, moving children and objects over, and returns the old frame
RwFrame* SetClumpFrame(RpClump* a_clump, RwFrame* a_frame) {
    RwFrame* old = static_cast<RwFrame*>(a_clump->object.parent);
    RwFrameForAllChildren(old, MoveChild, a_frame);
    a_clump->object.parent = a_frame;
    FrameSwap swap;
    swap.m_oldFrame = old;
    swap.m_newFrame = a_frame;
    fn_8030E62C(old, MoveObjectToFrame, &swap);
    return old;
}

// 0x800AE10C
// The frame's bone id (-1 if it has none)
int GetBoneId(void* a_frame) {
    int count = RpGeometryGetUserDataArrayCount(a_frame);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpGeometryGetUserDataArray(a_frame, i);
        if (array != 0 && strcmp("BoneID", RpUserDataArrayGetName(array)) == 0) {
            return RpUserDataArrayGetInt(array, 0);
        }
    }
    return -1;
}

// 0x800AE198
// Stops at the first frame with the name
static RwFrame* FindNamedFrame(RwFrame* a_frame, FrameSearch* a_search) {
    int count = RpGeometryGetUserDataArrayCount(a_frame);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpGeometryGetUserDataArray(a_frame, i);
        if (array != 0 && strcmp("name", RpUserDataArrayGetName(array)) == 0) {
            int nameCount = RpUserDataArrayGetNumElements(array);
            for (int j = 0; j < nameCount; j++) {
                if (strcmp(RpUserDataArrayGetString(array, j), a_search->m_name) == 0) {
                    a_search->m_frame = a_frame;
                    return 0;
                }
            }
        }
    }
    RwFrameForAllChildren(a_frame, (RwFrame* (*)(RwFrame*, void*))FindNamedFrame, a_search);
    if (a_search->m_frame != 0) {
        return 0;
    }
    return a_frame;
}

// 0x800AE288
RwFrame* FindFrameByName(RwFrame* a_frame, const char* a_name) {
    FrameSearch search;
    search.m_name = a_name;
    search.m_frame = 0;
    FindNamedFrame(a_frame, &search);
    return search.m_frame;
}

// 0x800AE368
void* FindClumpFrame(void* a_clump, const char* a_name) {
    RwFrame* root = static_cast<RwFrame*>(((RpClump*)a_clump)->object.parent);
    if (root != 0) {
        return FindFrameByName(root, a_name);
    }
    return 0;
}

// 0x800AE45C
// "" if the frame has no name
const char* GetFrameName(RwFrame* a_frame) {
    int count = RpGeometryGetUserDataArrayCount(a_frame);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpGeometryGetUserDataArray(a_frame, i);
        if (array != 0 && strcmp("name", RpUserDataArrayGetName(array)) == 0) {
            RpUserDataArrayGetNumElements(array);
            return RpUserDataArrayGetString(array, 0);
        }
    }
    return "";
}

// 0x800AE4F8
// "" if the material has no name
const char* GetMaterialName(RpMaterial* a_material) {
    int count = RpMaterialGetUserDataArrayCount(a_material);
    for (int i = 0; i < count; i++) {
        RpUserDataArray* array = RpMaterialGetUserDataArray(a_material, i);
        if (array != 0 && strcmp("name", RpUserDataArrayGetName(array)) == 0) {
            RpUserDataArrayGetNumElements(array);
            return RpUserDataArrayGetString(array, 0);
        }
    }
    return "";
}

// 0x800AE594
RwCamera* EndNudgedUpdate(RwCamera* a_camera) {
    RwCameraEndUpdate(a_camera);
    GXSetZScaleOffset(1.0f, 0.0f);
    return a_camera;
}

// 0x800AE5D0
void BeginNudgedUpdate(RwCamera* a_camera) {
    NudgeDepth();
    RwCameraBeginUpdate(a_camera);
}

// 0x800AE60C
// Stops at the first frame with a hierarchy
static RwFrame* FindHierarchy(RwFrame* a_frame, void* a_data) {
    RpHAnimHierarchy* hierarchy = RpHAnimFrameGetHierarchy(a_frame);
    if (hierarchy == 0) {
        RwFrameForAllChildren(a_frame, FindHierarchy, a_data);
        return a_frame;
    }
    *(RpHAnimHierarchy**)a_data = hierarchy;
    return 0;
}

// 0x800AE670
RpHAnimHierarchy* FindClumpHierarchy(RpClump* a_clump) {
    RpHAnimHierarchy* hierarchy = 0;
    RwFrameForAllChildren(static_cast<RwFrame*>(a_clump->object.parent), FindHierarchy, &hierarchy);
    return hierarchy;
}

// 0x800AE6AC
// Tints an atomic by an RGBA color (a_rgba NULL removes the tint)
RpAtomic* SetAtomicTint(RpAtomic* a_atomic, void* a_data) {
    const unsigned char* rgba = (const unsigned char*)a_data;
    a_atomic->geometry->flags |= 0x40; // geometry flag: use the material colors
    AtomicData* data = GetAtomicData(a_atomic);
    if (!(data->m_flags & ATOMIC_EMITTER)) {
        unsigned int& flags = GetMaterialFlags(a_atomic->geometry->matList.materials[0]);
        if (rgba != 0) {
            data->m_flags |= ATOMIC_TINTED;
            data->m_tint[0] = rgba[0];
            data->m_tint[1] = rgba[1];
            data->m_tint[2] = rgba[2];
            data->m_tint[3] = rgba[3];
            if (data->m_tint[3] != 0xFF) {
                if (data->m_savedPass == 0xFF) {
                    data->m_savedPass = data->m_pass;
                }
                data->m_pass = PASS_DIFFUSE_X;
                // The faded copy: alpha function 8, source blend 5, destination blend 6
                unsigned int old = flags;
                flags = (old & ~(0xF << MATERIAL_ALPHA_FUNC_SHIFT)) | (8 << MATERIAL_ALPHA_FUNC_SHIFT);
                flags = (flags & ~(0xF << MATERIAL_SRC_BLEND_SHIFT)) | (5 << MATERIAL_SRC_BLEND_SHIFT);
                flags = (flags & ~(0xF << MATERIAL_DEST_BLEND_SHIFT)) | (6 << MATERIAL_DEST_BLEND_SHIFT);
                data->m_fadeMaterialData = flags;
                flags = old;
                data->m_flags |= ATOMIC_FADED;
            } else {
                data->m_flags &= ~ATOMIC_FADED;
                if (data->m_savedPass != 0xFF) {
                    data->m_pass = data->m_savedPass;
                    data->m_savedPass = 0xFF;
                }
            }
        } else {
            data->m_flags &= ~(ATOMIC_TINTED | ATOMIC_FADED);
            if (data->m_savedPass != 0xFF) {
                data->m_pass = data->m_savedPass;
                data->m_savedPass = 0xFF;
            }
        }
    } else {
        // Recolor every particle of the emitter's point tank
        //! @bug: a_rgba is NULL when a model or a clump effect stops being tinted, and is read here for
        //! every particle of an emitter in its clump. Nothing uses this: every tint the game takes off
        //! is on a model without particles
#if FIX_BUGS
        // no tint to put on: the particles keep their colors until they die
        if (rgba == 0) {
            return a_atomic;
        }
#endif
        ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
#if AVOID_UB
        // without a PTank the offset is -1: there are no particles to recolor
        if (RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6) == -1) {
            return a_atomic;
        }
#endif
        ParticleEmitterPTank* tank =
            (ParticleEmitterPTank*)((char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6));
        RpPTankLockStruct lock;
        // RenderWare's lock flags: the colors
        RpPTankAtomicLock(tank->m_atomic, &lock, 2, 0xC0000000);
        unsigned int count = (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))->actPCount;
        unsigned char* color = lock.data;
        int stride = lock.stride;
        if (stride != 0) {
            for (unsigned int i = 0; i < count; i++) {
                color[0] = rgba[0];
                color[1] = rgba[1];
                color[2] = rgba[2];
                color[3] = rgba[3];
                color += stride;
            }
        }
        RpPTankAtomicUnlock(tank->m_atomic);
    }
    return a_atomic;
}

static inline const char* GetTextureName(RwTexture* a_texture) {
    return a_texture != 0 ? a_texture->name : "";
}

// The second key frame's data, past its pointer to the previous one
static inline const unsigned char* GetSecondKeyData(RtAnimInterpolator* a_interpolator) {
    return static_cast<const unsigned char*>(a_interpolator->pCurrentAnim->pFrames)
           + a_interpolator->currentAnimKeyFrameSize + sizeof(void*);
}

#if FIX_BUGS
// The same for any key frame
static inline const unsigned char* GetKeyData(RtAnimInterpolator* a_interpolator, int a_index) {
    return static_cast<const unsigned char*>(a_interpolator->pCurrentAnim->pFrames)
           + a_index * a_interpolator->currentAnimKeyFrameSize + sizeof(void*);
}
#endif

// 0x800AE9F4
// Orders two materials by texture, color, surface, animations, effects and pipeline (0 if alike;
// strict tells apart equal ones that have effects)
int CompareMaterials(RpMaterial* a_first, RpMaterial* a_second, unsigned char a_isStrict) {
    if (a_first == a_second) {
        return 0;
    }
    RwTexture* texA = a_first->texture;
    RwTexture* texB = a_second->texture;
    const char* nameA = GetTextureName(texA);
    const char* nameB = GetTextureName(texB);
    int order = stricmp(nameA, nameB);
    if (order != 0) {
        return order;
    }
    int red = a_first->color.red - a_second->color.red;
    if (labs(red) > 5) {
        return red;
    }
    int green = a_first->color.green - a_second->color.green;
    if (labs(green) > 5) {
        return green;
    }
    int blue = a_first->color.blue - a_second->color.blue;
    if (labs(blue) > 5) {
        return blue;
    }
    int alpha = a_first->color.alpha - a_second->color.alpha;
    if (labs(alpha) > 5) {
        return alpha;
    }
    float difference = a_first->surfaceProps.diffuse - a_second->surfaceProps.diffuse;
    if (5.0f / 256.0f < fabsf(difference)) {
        return (int)(255.0f * difference);
    }
    difference = a_first->surfaceProps.ambient - a_second->surfaceProps.ambient;
    if (5.0f / 256.0f < fabsf(difference)) {
        return (int)(255.0f * difference);
    }
    difference = a_first->surfaceProps.specular - a_second->surfaceProps.specular;
    if (5.0f / 256.0f < fabsf(difference)) {
        return (int)(255.0f * difference);
    }
    int hasAnimA = RpMaterialUVAnimExists(a_first);
    int hasAnimB = RpMaterialUVAnimExists(a_second);
    if (hasAnimA != hasAnimB) {
        return hasAnimA - hasAnimB;
    }
    if (hasAnimA != 0 && hasAnimB != 0) {
        int k;
        for (int i = 0; i < 8; i++) {
            RtAnimInterpolator* interpA = RpMaterialUVAnimGetInterpolator(a_first, i);
            RtAnimInterpolator* interpB = RpMaterialUVAnimGetInterpolator(a_second, i);
            if (interpA != 0 && interpB != 0) {
                RtAnimAnimation* animA = interpA->pCurrentAnim;
                RtAnimAnimation* animB = interpB->pCurrentAnim;
                int typeA = animA->interpInfo->typeID;
                int typeB = animB->interpInfo->typeID;
                if (typeA != typeB) {
                    return typeA - typeB;
                }
                int keysA = animA->numFrames;
                int keysB = animB->numFrames;
                if (keysA != keysB) {
                    return keysA - keysB;
                }
                float timeA = animA->duration;
                float timeB = animB->duration;
                if (timeA != timeB) {
                    if (timeA < timeB) {
                        return -1;
                    }
                    return 1;
                }
                for (k = 0; k < interpA->pCurrentAnim->numFrames; k++) {
                    //! @bug: k is not used, so every pass compares the second key frame: animations
                    //! that differ only in other key frames count as the same. No effect in the game: only Don the
                    //! Whale's eyelids in the cutscenes are such a pair that is shown, and no scene moves them
#if FIX_BUGS
                    int difference = memcmp(GetKeyData(interpA, k), GetKeyData(interpB, k),
                                            interpA->pCurrentAnim->interpInfo->animKeyFrameSize - sizeof(void*));
#else
                    int difference = memcmp(GetSecondKeyData(interpA), GetSecondKeyData(interpB),
                                            interpA->pCurrentAnim->interpInfo->animKeyFrameSize - sizeof(void*));
#endif
                    if (difference != 0) {
                        return difference;
                    }
                }
            } else if (interpA != 0 || interpB != 0) {
                int difference = interpA != 0;
                difference -= interpB != 0;
                return difference;
            }
        }
    }
    int dataOrder = CompareMaterialData(GetMaterialData(a_first), GetMaterialData(a_second));
    if (dataOrder != 0) {
        return dataOrder;
    }
    int effects = RpMatFXMaterialGetEffects(a_first);
    int effectsB = RpMatFXMaterialGetEffects(a_second);
    if (effects != effectsB) {
        return effects - effectsB;
    }
    switch (effects) {
    case 0:
    case 1:
        break;
    case 2: {
        float coefA = RpMatFXMaterialGetEnvMapCoefficient(a_first);
        float coefB = RpMatFXMaterialGetEnvMapCoefficient(a_second);
        difference = coefA - coefB;
        if (0.1f < fabsf(difference)) {
            return (int)(255.0f * difference);
        }
        RwTexture* textureA = RpMatFXMaterialGetEnvMapTexture(a_first);
        RwTexture* textureB = RpMatFXMaterialGetEnvMapTexture(a_second);
        const char* nameA = GetTextureName(textureA);
        const char* nameB = GetTextureName(textureB);
        int envOrder = stricmp(nameA, nameB);
        if (envOrder != 0) {
            return envOrder;
        }
        int alphaA = RpMatFXMaterialGetEnvMapFrameBufferAlpha(a_first);
        int alphaB = RpMatFXMaterialGetEnvMapFrameBufferAlpha(a_second);
        if (alphaA != alphaB) {
            return alphaA - alphaB;
        }
        if (a_isStrict != 0) {
            return (uintptr_t)a_first - (uintptr_t)a_second;
        }
        break;
    }
    case 4:
    case 6: {
        RwTexture* textureA = RpMatFXMaterialGetDualTexture(a_first);
        RwTexture* textureB = RpMatFXMaterialGetDualTexture(a_second);
        const char* nameA = GetTextureName(textureA);
        const char* nameB = GetTextureName(textureB);
        int dualOrder = stricmp(nameA, nameB);
        if (dualOrder != 0) {
            return dualOrder;
        }
        int srcA, dstA, srcB, dstB;
        RpMatFXMaterialGetDualBlendModes(a_first, &srcA, &dstA);
        RpMatFXMaterialGetDualBlendModes(a_second, &srcB, &dstB);
        if (srcA != srcB) {
            return srcA - srcB;
        }
        if (dstA != dstB) {
            return dstA - dstB;
        }
        if (a_isStrict != 0) {
            return (uintptr_t)a_first - (uintptr_t)a_second;
        }
        break;
    }
    }
    void* pipeA = a_first->pipeline;
    void* pipeB = a_second->pipeline;
    if (pipeA != pipeB) {
        return (uintptr_t)pipeA - (uintptr_t)pipeB;
    }
    return 0;
}
