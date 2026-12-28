// The file name is made up (the original's isn't known).
// The effect that plays a model: a clone of a clump with its animation and particle emitters, and a
// fade that sets the alpha of its particles and materials. The names are made up; unknown ones keep
// their addresses.
#include "game/effects/FxMesh.h"
#include "game/effects/ParticleTrail.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/GamePlugins.h"
#include "game/rendering/WorldRenderer.h"
#include "game/animation/ScaleKeyFrames.h"
#include "engine/animation/AnimClip.h"
#include "engine/files/ResourceSystem.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"
#include "engine/rendering/ParticleEmitter.h"
#include "engine/rendering/RwPTank.h"
#include <math.h>

// The part of an atomic's plugin data the fade sets
struct FadeAtomicData {
    /* 0x00 */ int unk0[4];              // part of AtomicData, not used here
    /* 0x10 */ unsigned short m_flags;    // ATOMIC_
    /* 0x12 */ unsigned char unk12[2];   // part of AtomicData, not used here
    /* 0x14 */ unsigned char m_drawMode;  // PASS_
    /* 0x15 */ unsigned char m_savedPass;
    /* 0x16 */ unsigned char m_alpha;
    /* 0x17 */ unsigned char unk17[13];  // part of AtomicData, not used here
    /* 0x24 */ unsigned int m_materialFlags;
};

// RenderWare (only the parts used)
extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* a_clump, RpAtomic* (*a_callback)(RpAtomic* a_atomic, void* a_data),
                              void* a_data);
bool RpClumpDestroy(RpClump* a_clump);
int RpPTankAtomicLock(RpAtomic* a_atomic, RpPTankLockStruct* a_lock, unsigned int a_fields,
                      unsigned int a_flags);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* a_atomic);
extern int _rpPTankAtomicDataOffset;
void RpHAnimFrameSetHierarchy(RpHAnimHierarchy* a_hierarchy);
void RpHAnimHierarchyDestroy(RpHAnimHierarchy* a_hierarchy);
RwStream* RwStreamReadInt32(RwStream* a_stream, int* a_ints, unsigned int a_size);
RwStream* RwStreamReadReal(RwStream* a_stream, float* a_reals, unsigned int a_size);
RwStream* RwStreamRead(RwStream* a_stream, void* a_bytes, unsigned int a_size);
ParticleEmitter* RpPrtStdAtomicGetEmitter(RpAtomic* a_atomic);
RpAtomic* RpPrtStdAtomicUpdate(RpAtomic* a_atomic, void* a_dt);
void fn_80351788(RpClump* a_clump);
RpClump* fn_80351C54(RpClump* a_clump);
}
char* strlwr(char* a_string);

// What FadeAtomic sets the alpha to (255 is opaque)
unsigned int g_fadeAlpha;

// The emitter's standard settings (property 1)
static inline ParticleEmitterStandard* GetStandardSettings(ParticleEmitter* a_emitter) {
    return (ParticleEmitterStandard*)((char*)a_emitter +
                                      RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 1));
}

// 0x800A6384
FxMesh::FxMesh() {
    m_clump = 0;
    m_anim = 0;
    m_hierarchy = 0;
    m_particleLife = 0.0f;
    m_startAlpha = 1.0f;
    m_endAlpha = 1.0f;
    m_fadeCurve = FADE_LINEAR;
    // Source alpha, and one minus it
    m_srcBlend = 5;
    m_destBlend = 6;
    m_bendFade = false;
    m_fadeParticles = false;
    m_oneShot = false;
    m_sphere.center.x = m_sphere.center.y = m_sphere.center.z = 0.0f;
    m_sphere.radius = 0.0f;
}

// 0x800A63F8
FxMesh::~FxMesh() {
    SetClump(0);
}

// 0x800A646C
FxEffect* FxMesh::Clone() {
    FxMesh* copy = (FxMesh*)FxEffect::Clone();
    copy->m_time = m_time;
    copy->m_particleLife = m_particleLife;
    copy->m_startAlpha = m_startAlpha;
    copy->m_endAlpha = m_endAlpha;
    copy->m_fadeCurve = m_fadeCurve;
    copy->m_bendFade = m_bendFade;
    copy->m_fadeParticles = m_fadeParticles;
    copy->m_oneShot = m_oneShot;
    copy->m_srcBlend = m_srcBlend;
    copy->m_destBlend = m_destBlend;
    copy->SetClump(m_clump);
    return copy;
}

// 0x800A6500
static RpAtomic* RestartEmitter(RpAtomic* a_atomic, void* a_data) {
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        ParticleEmitterStandard* settings = GetStandardSettings(emitter);
        settings->m_nextEmitTime = 0.0f;
        settings->m_time = 0.0f;
        settings->m_lastEmitTime = 0.0f;
    }
    return a_atomic;
}

// 0x800A6564
// Raises *a_data to how long the atomic's emitter lasts
static RpAtomic* FindEmitterLifetime(RpAtomic* a_atomic, void* a_data) {
    float* longest = (float*)a_data;
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        ParticleEmitterStandard* settings = GetStandardSettings(emitter);
        float first = settings->m_life + settings->m_lifeVariation;
        float longer = settings->m_emissionGap + settings->m_emissionGapBias;
        longer = first > longer ? first : longer;
        *longest = *longest > longer ? *longest : longer;
    }
    return a_atomic;
}

// 0x800A6600
// Updates the atomic's emitter by *a_step, keeping its particles' rotations from -pi to pi
static RpAtomic* StepEmitter(RpAtomic* a_atomic, void* a_step) {
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        RpPrtStdAtomicUpdate(a_atomic, a_step);
        int offset = RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6);
        if (offset != -1) {
            ParticleEmitterPTank* tank = (ParticleEmitterPTank*)((char*)emitter + offset);
            RpPTankLockStruct lock;
            // RenderWare's lock flags: the rotations
            if (RpPTankAtomicLock(tank->m_atomic, &lock, 0x20, 0x80000000)) {
                int count = (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))
                                ->actPCount;
                for (int i = 0; i < count; i++) {
                    float* rotation = (float*)lock.data;
                    while (*rotation > 3.1415927f) {
                        *rotation -= 6.2831855f;
                    }
                    while (*rotation < -3.1415927f) {
                        *rotation += 6.2831855f;
                    }
                    lock.data += lock.stride;
                }
                RpPTankAtomicUnlock(tank->m_atomic);
            }
        }
    }
    return a_atomic;
}

// 0x800A6710
void FxMesh::SetClump(RpClump* a_clump) {
    if (a_clump == m_clump) {
        return;
    }
    SetAnim(0);
    if (m_clump != 0) {
        if (m_hierarchy != 0) {
            RpHAnimFrameSetHierarchy(m_hierarchy);
            RpHAnimHierarchyDestroy(m_hierarchy);
            m_hierarchy = 0;
        }
        RpClumpDestroy(m_clump);
    }
    m_particleLife = 0.0f;
    m_clump = a_clump;
    if (m_clump != 0) {
        m_clump = fn_80351C54(m_clump);
        RpClump* clone = m_clump;
        if (clone != 0) {
            GetWorldRenderer()->AddClump(clone, 0);
            m_hierarchy = FindClumpHierarchy(m_clump);
            if (m_hierarchy != 0) {
                // RenderWare's flag, as AnimBlender::SetHierarchy sets for a_modelling
                m_hierarchy->flags |= 0x1000;
            }
            RpClumpForAllAtomics(m_clump, FindEmitterLifetime, &m_particleLife);
            if (m_clump != 0) {
                SetClumpEmitterBlend(m_clump, m_srcBlend, m_destBlend);
            }
            RpHAnimHierarchy* original = FindClumpHierarchy(a_clump);
            if (original != 0 && original->interpolator->pCurrentAnim != 0) {
                SetAnim(original->interpolator->pCurrentAnim);
            }
        } else {
            m_hierarchy = 0;
        }
    } else {
        m_hierarchy = 0;
    }
}

// 0x800A6860
void FxMesh::SetAnim(RtAnimAnimation* a_anim) {
    if (a_anim != m_anim) {
        m_anim = a_anim;
    }
    if (m_anim == 0) {
        return;
    }
    fn_8037CF68(m_hierarchy->interpolator, m_anim);
    fn_8032C154(m_hierarchy);
    // 0x101 is the scheme of ScaleKeyFrame: the sphere is grown by the largest scale
    if (m_clump != 0 && a_anim->interpInfo->typeID == 0x101) {
        ScaleKeyFrame* keys = (ScaleKeyFrame*)a_anim->pFrames;
        GetClumpBoundingSphere(m_clump, &m_sphere);
        ScaleKeyFrame* key = keys;
        float reach = 0.0f;
        for (int i = 0; i < m_anim->numFrames; i++, key++) {
            float scale = key->m_scale.x > key->m_scale.y ? key->m_scale.x : key->m_scale.y;
            scale = scale > key->m_scale.z ? scale : key->m_scale.z;
            reach = Greater(reach, m_sphere.radius * scale);
        }
        m_sphere.radius = reach;
    }
}

// 0x800A6958
// Has an atomic drawn faded to g_fadeAlpha; an emitter instead has its particles' alpha scaled, if
// m_fadeParticles
static RpAtomic* FadeAtomic(RpAtomic* a_atomic, void* a_data) {
    FxMesh* effect = (FxMesh*)a_data;
    a_atomic->geometry->flags |= 0x40;  // geometry flag: use the material colors
    FadeAtomicData* plugin = (FadeAtomicData*)((char*)a_atomic + g_atomicDataOffset);
    if (!(plugin->m_flags & ATOMIC_EMITTER)) {
        unsigned int* flags =
            (unsigned int*)((char*)a_atomic->geometry->matList.materials[0] + g_materialDataOffset);
        plugin->m_flags |= ATOMIC_FADED | ATOMIC_ALPHA_SCALED;
        plugin->m_alpha = g_fadeAlpha;
        plugin->m_drawMode = PASS_DIFFUSE_X;
        unsigned int savedFlags = *flags;
        *flags = (*flags & ~(0xF << MATERIAL_ALPHA_FUNC_SHIFT)) | (8 << MATERIAL_ALPHA_FUNC_SHIFT);
        int destBlend = (*flags >> MATERIAL_DEST_BLEND_SHIFT) & 0xF;
        if (destBlend == 1) {
            *flags = (*flags & ~(0xF << MATERIAL_SRC_BLEND_SHIFT)) | (5 << MATERIAL_SRC_BLEND_SHIFT);
            *flags = (*flags & ~(0xF << MATERIAL_DEST_BLEND_SHIFT)) | (6 << MATERIAL_DEST_BLEND_SHIFT);
        }
        plugin->m_materialFlags = *flags;
        *flags = savedFlags;
    } else if (effect->m_fadeParticles) {
        ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
#if AVOID_UB
        // without a PTank the offset is -1: there are no particles to fade
        if (RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6) == -1) {
            return a_atomic;
        }
#endif
        ParticleEmitterPTank* tank =
            (ParticleEmitterPTank*)((char*)emitter +
                                    RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6));
        RpPTankLockStruct lock;
        // RenderWare's lock flags: the colors
        RpPTankAtomicLock(tank->m_atomic, &lock, 2, 0xC0000000);
        unsigned int count =
            (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))->actPCount;
        unsigned char* color = lock.data;
        int stride = lock.stride;
        for (unsigned int i = 0; i < count; i++) {
            color[3] = (color[3] * g_fadeAlpha) >> 8;
            color += stride;
        }
        RpPTankAtomicUnlock(tank->m_atomic);
    }
    return a_atomic;
}

// 0x800A6BA0
void FxMesh::Update(float a_dt) {
    float step = a_dt;
    float time;
    m_time += a_dt;
    float length = GetLength();
    if (m_oneShot && m_time > length) {
        m_time = length;
    }
    if (m_time > length) {
        m_time = fmod(m_time, length);
        if (m_clump != 0) {
            RpClumpForAllAtomics(m_clump, RestartEmitter, 0);
        }
    }
    if (m_anim != 0) {
        time = m_time;
        float duration = m_anim->duration;
        if (time >= duration && m_particleLife < duration) {
            step = 0.0f;
            if (m_clump != 0) {
                RpClumpForAllAtomics(m_clump, RestartEmitter, 0);
            }
        }
        duration = m_anim->duration;
        if (m_particleLife > duration && time > duration) {
            time = duration;
        }
        RtAnimInterpolatorSetCurrentTime(m_hierarchy->interpolator, time);
        RpHAnimHierarchyUpdateMatrices(m_hierarchy);
    }
    if (m_clump != 0) {
        if (step) {
            RpClumpForAllAtomics(m_clump, StepEmitter, &step);
        }
        time = m_time;
        RpClump* clump = m_clump;
        length = GetLength();
        float phase = time == length ? length : (float)fmod(time, length);
        float fade = phase / length;
        fade = fade < 0.0f ? 0.0f : (fade > 1.0f ? 1.0f : fade);
        switch (m_fadeCurve) {
        case FADE_LINEAR:
            break;
        case FADE_SINE_OUT:
            fade = sin(1.5707964f * fade);
            break;
        case FADE_SINE_IN:
            fade = 1.0f - (float)cos(1.5707964f * fade);
            break;
        }
        float alpha = fade * m_endAlpha + (1.0f - fade) * m_startAlpha;
        if (m_bendFade) {
            alpha *= (float)exp(1.0f - alpha);
        }
        g_fadeAlpha = (unsigned int)(255.0f * alpha);
        RpClumpForAllAtomics(clump, FadeAtomic, this);
    }
}

// 0x800A6E0C
void FxMesh::Draw() {
    if (m_clump != 0) {
        fn_80351788(m_clump);
    }
}

// 0x800A6E38
// The file has the fade and the blending (by version) and the name of the model
bool FxMesh::Read(RwStream* a_stream, bool a_unused) {
    FxEffect::Read(a_stream, a_unused);
    int version;
    RwStreamReadInt32(a_stream, &version, sizeof(version));
    if (version >= 2) {
        RwStreamReadReal(a_stream, &m_startAlpha, sizeof(m_startAlpha));
        RwStreamReadReal(a_stream, &m_endAlpha, sizeof(m_endAlpha));
        RwStreamReadInt32(a_stream, &m_fadeCurve, sizeof(m_fadeCurve));
        RwStreamRead(a_stream, &m_bendFade, sizeof(m_bendFade));
    }
    if (version >= 3) {
        RwStreamRead(a_stream, &m_fadeParticles, sizeof(m_fadeParticles));
    }
    int length;
    char name[0x100];
    RwStreamReadInt32(a_stream, &length, sizeof(length));
#if AVOID_UB
    // a longer name would run past the buffer
    if (length < 0 || length >= (int)sizeof(name)) {
        return false;
    }
#endif
    RwStreamRead(a_stream, name, length);
    name[length] = 0;
    if (version >= 4) {
        RwStreamReadInt32(a_stream, &m_srcBlend, sizeof(m_srcBlend));
        RwStreamReadInt32(a_stream, &m_destBlend, sizeof(m_destBlend));
    }
    strlwr(name);
    ResourceFile* resource = FindResource(name);
    if (resource != 0) {
        RpClump* clump = (RpClump*)resource->GetData();
        SetClump(clump);
    } else {
        return false;
    }
    return true;
}

// 0x800A6F80
float FxMesh::GetLength() {
    float length = m_particleLife;
    if (m_anim != 0) {
        length = m_anim->duration > length ? m_anim->duration : length;
    }
    if (length == 0.0f) {
        return 1.0f;
    }
    return length;
}

// 0x800A6FBC
int FxMesh::GetType() {
    return 2;
}
