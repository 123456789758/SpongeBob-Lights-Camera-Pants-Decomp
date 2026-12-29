// The file name is made up (the original's isn't known).
// WindFollower and IPfxWindFollower: a particle effect kept around the camera, set up from the
// object's settings and blown by a named Wind. Plus its SetWind and GetWind script functions.
// SetWind and GetWind are real; the other names are made up or address names.
// A leftover: no level places a WindFollower, and no script calls SetWind or GetWind.
#include "game/objects/WindFollower.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/objects/Wind.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/camera/Camera.h"
#include "game/rendering/Viewport.h"
#include "engine/objects/parts/Module.h"
#include "engine/world/World.h"
#include <math.h>
#include <string.h>
#include <new>
#include "engine/macros.h"
#include "gmThread.h"
#include "gmVector3Lib.h"
#include "engine/objects/RpClump.h"

extern "C" {
float RwV3dNormalize(RwV3d* out, const RwV3d* in);
bool RpPTankAtomicDestroy(RpAtomic* ptank);
// Makes an emitter's particle tank
ParticleEmitter* _rpPrtStdEmitterCreatePTank(ParticleEmitter* emitter);
// Clears an emitter's particles
void ClearEmitterParticles(ParticleEmitter* emitter);
}

inline Vector3::Vector3() {}

// The game's time and this frame's length
extern unsigned int g_timeMs;
extern float g_frameTime;

extern "C" {
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* out, const RwMatrixTag* in);
}

// 0x800B962C
WindFollower::WindFollower(const GameObjectHandle& a_handle, int a_type)
    : GameObject(a_handle, a_type | TYPE_FLAG_WIND_FOLLOWER) {
}

// 0x800B9674
WindFollower::~WindFollower() {
}

// 0x800B96DC
bool WindFollower::Init(World* a_world, ObjectData* a_data) {
    WindFollowerData* followerData = static_cast<WindFollowerData*>(a_data);
    GameObject::Init(a_world, a_data);
    memcpy(&m_emitterWidth, followerData->m_settings, sizeof(followerData->m_settings));
    ReleaseRender();
    if (followerData->m_effectData != 0) {
        m_render = CreateIPfxWindFollower(this, followerData->m_effectData);
    }
    return true;
}

// 0x800B9748
// Recreates each emitter's particle tank with m_maxParticles, and copies the settings into it
void WindFollower::OnLoaded() {
    GameObject::OnLoaded();
    if (m_render == 0 || m_render->GetClump() == 0) {
        return;
    }
    if (m_windName != 0) {
        m_wind = static_cast<Wind*>(m_world->FindObject(m_windName));
    } else {
        m_wind = 0;
    }
    PlaceWindFollower(static_cast<IPfxWindFollower*>(m_render));
    RpClumpForAllAtomics(m_render->GetClump(), OrthoNormalizeAtomic, 0);

    Array<ParticleEmitter*> emitters;
    RpClumpForAllAtomics(m_render->GetClump(), CollectEmitter, &emitters);
    unsigned int i;
    for (i = 0; i < emitters.m_size; i++) {
        ParticleEmitter* emitter = emitters.m_data[i];
#if AVOID_UB
        // without a PTank the offset is -1: there is no tank to remake, so the emitter stays as it is
        if (RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6) == -1) {
            continue;
        }
#endif
        ParticleEmitterPTank* tank = EMITTER_PTANK(emitter);
        ParticleEmitterStandard* standard = EMITTER_STANDARD(emitter);

        // New tank, same blending
        int src = PTANK_DATA(tank->m_atomic)->publicData.srcBlend;
        int dst = PTANK_DATA(tank->m_atomic)->publicData.dstBlend;
        ClearEmitterParticles(emitter);
        RpPTankAtomicDestroy(tank->m_atomic);
        tank->m_atomic = 0;
        emitter->m_maxParticles = m_maxParticles;
        standard->m_maxParticles = m_maxParticles;
        tank->m_maxParticles = m_maxParticles;
        _rpPrtStdEmitterCreatePTank(emitter);
        PTANK_DATA(tank->m_atomic)->publicData.srcBlend = src;
        PTANK_DATA(tank->m_atomic)->publicData.dstBlend = dst;
        // RenderWare's flag for changed blend modes
        PTANK_DATA(tank->m_atomic)->instFlags |= 0x10000000;
        PTANK_DATA(tank->m_atomic)->publicData.vertexAlphaBlend = src != 2 || dst != 1;

        int offset = RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 5);
        if (offset >= 0) {
            // The particles have sizes of their own
            EmitterSizes* size = (EmitterSizes*)((char*)emitter + offset);
            size->m_start.x = m_particleWidth;
            size->m_start.y = m_particleHeight;
            size->m_startVariance.x = m_particleWidthVariance;
            size->m_startVariance.y = m_particleHeightVariance;
            size->m_end.x = size->m_start.x;
            size->m_end.y = size->m_start.y;
            size->m_endVariance.x = 0.0f;
            size->m_endVariance.y = 0.0f;
        } else {
            // One size for all, set on every emitter's tank
            Array<RpAtomic*> tanks;
            RpClumpForAllAtomics(m_render->GetClump(), CollectEmitterPTank, &tanks);
            //! @bug: reuses the outer loop's i, so it ends here: with two or more emitters without
            //! particle sizes, those after the first get no new tank and no settings. Nothing in the
            //! game does this: no level places a WindFollower.
#if FIX_BUGS
            for (unsigned int j = 0; j < tanks.m_size; j++)
#else
            for (i = 0; i < tanks.m_size; i++)
#endif
            {
#if FIX_BUGS
                RpAtomic* ptank = tanks.m_data[j];
#else
                RpAtomic* ptank = tanks.m_data[i];
#endif
                RwV2d size = {m_particleWidth, m_particleHeight};
                PTANK_DATA(ptank)->publicData.cSize = size;
                // RenderWare's flag for a changed size
                PTANK_DATA(ptank)->instFlags |= 0x4000;
            }
        }

        standard->m_spawnHalfSize.x = m_emitterWidth;
        standard->m_spawnHalfSize.y = m_height / 30.0f;
        standard->m_spawnHalfSize.z = m_emitterDepth;
        standard->m_emissionGap = m_emissionGap;
        standard->m_emissionGapBias = m_emissionGapBias;
        standard->m_emissionRate = m_emissionRate;
        standard->m_emissionRateBias = m_emissionRateBias;
        standard->m_velocity = m_velocity;
        standard->m_velocityBias = m_velocityBias;
        standard->m_life = m_particleLife;
        standard->m_lifeVariation = m_particleLifeVariance;
        if (m_wind != 0) {
            Wind* wind = m_wind;
            standard->m_force.x = wind->m_wind.x;
            standard->m_force.y = wind->m_wind.y;
            standard->m_force.z = wind->m_wind.z;
        }
    }
    static_cast<IPfxWindFollower*>(m_render)->WarmUp(true);
}

// 0x800B9AE0
IPfxWindFollower* CreateIPfxWindFollower(WindFollower* a_object, PartData* a_data) {
    IPfxWindFollower* part = new (MemAlloc(sizeof(IPfxWindFollower), 0)) IPfxWindFollower;
    part->SetUpFollower(a_object, a_data);
    return part;
}

// 0x800B9B88
bool IPfxWindFollower::SetUpFollower(GameObject* a_object, PartData* a_data) {
    Setup(a_object, a_data);
    m_warmsUp = m_needsWarmUp;
    m_needsWarmUp = false;
    m_follower = static_cast<WindFollower*>(a_object);
    m_isWindFollower = true;
    return true;
}

static inline void AddV3d(RwV3d* a_point, const RwV3d* a_offset) {
    a_point->x += a_offset->x;
    a_point->y += a_offset->y;
    a_point->z += a_offset->z;
}

static inline void ResetMatrix(RwMatrixTag* a_matrix) {
    a_matrix->right.x = a_matrix->up.y = a_matrix->at.z = 1.0f;
    a_matrix->right.y = a_matrix->right.z = a_matrix->up.x = 0.0f;
    a_matrix->up.z = a_matrix->at.x = a_matrix->at.y = 0.0f;
    a_matrix->pos.x = a_matrix->pos.y = a_matrix->pos.z = 0.0f;
    a_matrix->flags |= MATRIX_IDENTITY | MATRIX_UNIT_AXES | MATRIX_ORTHOGONAL_AXES;
}

static inline Wind* GetFollowedWind(WindFollower* a_object) {
    return a_object->m_wind;
}

// 0x800B9BF4
// m_height above the camera, back along the wind, and facing as the camera does but level
void PlaceWindFollower(IPfxWindFollower* a_part) {
    RpClump* clump = a_part->GetClump();
    if (clump != 0) {
        RwFrame* frame = static_cast<RwFrame*>(clump->object.parent);
        RwMatrixTag matrix;
        ResetMatrix(&matrix);
        Camera* camera = g_drawingViewport != 0 ? g_drawingViewport->GetCamera() : 0;
        const RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
        matrix.pos.x = ltm->pos.x;
        matrix.pos.y = ltm->pos.y;
        matrix.pos.z = ltm->pos.z;
        matrix.pos.y += a_part->m_follower->m_height;
        Wind* wind = GetFollowedWind(a_part->m_follower);
        if (wind != 0) {
            Vector3 dir(wind->m_wind);
            Normalize(dir);
            Vector3 back = dir * -wind->m_settings.m_followerBackOffset;
            AddV3d(&matrix.pos, (RwV3d*)&back);
        }
        matrix.right.x = ltm->right.x;
        matrix.right.y = ltm->right.y;
        matrix.right.z = ltm->right.z;
        matrix.right.y = 0.0f;
        RwV3dNormalize(&matrix.right, &matrix.right);
        matrix.right.x = -matrix.right.x;
        matrix.right.y = -matrix.right.y;
        matrix.right.z = -matrix.right.z;
        matrix.at.x = ltm->at.x;
        matrix.at.y = ltm->at.y;
        matrix.at.z = ltm->at.z;
        matrix.at.y = 0.0f;
        RwV3dNormalize(&matrix.at, &matrix.at);
        matrix.flags = MATRIX_UNIT_AXES | MATRIX_ORTHOGONAL_AXES;
        TransformFrame(frame, &matrix, 0);
    }
}

static inline void SetEmitterForce(ParticleEmitterStandard* a_standard, Wind* a_wind) {
    if (a_wind != 0) {
        a_standard->m_force.x = a_wind->m_wind.x;
        a_standard->m_force.y = a_wind->m_wind.y;
        a_standard->m_force.z = a_wind->m_wind.z;
    }
}

// 0x800B9EF0
bool IPfxWindFollower::PrepareDraw() {
    if (m_enabled) {
        PlaceWindFollower(this);
        RpClump* clump = GetClump();
        if (clump == 0) {
            return false;
        }
        m_emitters.Resize(0);
        RpClumpForAllAtomics(clump, CollectEmitter, &m_emitters);
        for (unsigned int i = 0; i < m_emitters.m_size; i++) {
            ParticleEmitter* emitter = m_emitters.m_data[i];
            ParticleEmitterStandard* standard = EMITTER_STANDARD(emitter);
            SetEmitterForce(standard, m_follower->m_wind);
        }
    }
    return IPfx::PrepareDraw();
}

// 0x800BA010
RpAtomic* CollectEmitterPTank(RpAtomic* a_atomic, void* a_data) {
    Array<RpAtomic*>* tanks = static_cast<Array<RpAtomic*>*>(a_data);
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    // without a PTank the offset is -1: there is no tank to collect
#if AVOID_UB
    if (emitter != 0 && RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6) != -1)
#else
    if (emitter != 0)
#endif
    {
        ParticleEmitterPTank* tank = EMITTER_PTANK(emitter);
        tanks->Add(tank->m_atomic);
    }
    return a_atomic;
}

// 0x800BA0AC
RpAtomic* OrthoNormalizeAtomic(RpAtomic* a_atomic, void* a_data) {
    RwMatrixTag* matrix = &static_cast<RwFrame*>(a_atomic->object.object.parent)->modelling;
    RwMatrixOrthoNormalize(matrix, matrix);
    RwFrameTransform(static_cast<RwFrame*>(a_atomic->object.object.parent), matrix, 0);
    return a_atomic;
}

// 0x800BA104
RpAtomic* CollectEmitter(RpAtomic* a_atomic, void* a_data) {
    Array<ParticleEmitter*>* emitters = static_cast<Array<ParticleEmitter*>*>(a_data);
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        emitters->Add(emitter);
    }
    return a_atomic;
}

// NULL if there's no object by that name
static inline GameObject* FollowWind(WindFollower* a_object, const char* a_name) {
    GameObject* wind = a_object->m_world->FindObject(a_name);
    if (wind != 0) {
        a_object->m_wind = static_cast<Wind*>(wind);
        return a_object->m_wind;
    }
    return 0;
}

// 0x800BA188
// SetWind(name)
int gmfWindFollowerSetWind(gmThread* a_thread) {
    WindFollower* object = (WindFollower*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_STRING_PARAM(name, 0);
        if (FollowWind(object, name) != 0) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x800BA23C
// GetWind()
int gmfWindFollowerGetWind(gmThread* a_thread) {
    WindFollower* object = (WindFollower*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (object->m_wind != 0) {
            IScript* script = object->m_wind->GetOrCreateScript();
            a_thread->PushUser(script->GetUserObject());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_windFollowerLib[] = {
    {"SetWind", gmfWindFollowerSetWind},
    {"GetWind", gmfWindFollowerGetWind},
};

// 0x800BA2F0
void BindWindFollowerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_windFollowerLib, ARRAY_SIZE(s_windFollowerLib));
}

// 0x800BA320
IPfxWindFollower::~IPfxWindFollower() {
}
