// The file name is made up (the original's isn't known).
// The particle effect part: the RenderWare particle emitters in the object's model, warmed up when
// switched on, and stopped after one shot. Then its script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IPfx.h"
#include "engine/macros.h"
#include "engine/memory/EngineHeap.h"
#include "game/rendering/GamePlugins.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/rendering/ParticleEmitter.h"
#include "engine/rendering/RwPTank.h"
#include "engine/world/World.h"
#include <stdlib.h>

// RenderWare (only the parts used)
struct RpAtomic;
struct RpClump;

extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
int RpPTankAtomicLock(RpAtomic* atomic, RpPTankLockStruct* lock, unsigned int fields, unsigned int flags);
RpAtomic* RpPTankAtomicUnlock(RpAtomic* atomic);
extern int _rpPTankAtomicDataOffset;
ParticleEmitter* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);
int RpPrtStdPropTabGetPropOffset(void* propTab, int prop);
RpAtomic* RpPrtStdAtomicUpdate(RpAtomic* atomic, void* dt);
}

// Sets the length of the particle trails of a clump's emitters
extern "C" {
void SetClumpTrailLength(void* a_clump, int a_length);
}

void CallOnLoaded(GameObject* a_object);
void CallOnUnloaded(GameObject* a_object);

extern gmMachine* g_scriptMachine;
extern gmType GM_GAMEOBJECT;
// Whether the game is paused
extern bool g_animationPaused;

static inline ParticleEmitterStandard* GetStandard(ParticleEmitter* a_emitter) {
    return (ParticleEmitterStandard*)
            ((char*)a_emitter + RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 1));
}

// The shortest step the emitters are warmed up by
float s_minWarmUpStep = 1.0f / 60.0f;

// The limits of the scripts' settings
int s_minRate = 1;
int s_maxRate = 500;
#pragma explicit_zero_data on
int s_minRateBias = 0;
#pragma explicit_zero_data off
int s_maxRateBias = 500;
#pragma explicit_zero_data on
float s_minGap = 0.0f;
#pragma explicit_zero_data off
float s_maxGap = 10.0f;
#pragma explicit_zero_data on
float s_minGapBias = 0.0f;
#pragma explicit_zero_data off
float s_maxGapBias = 10.0f;
float s_minVel = -100.0f;
float s_maxVel = 100.0f;
float s_minVelBias = -100.0f;
float s_maxVelBias = 100.0f;
#pragma explicit_zero_data on
float s_minLife = 0.0f;
#pragma explicit_zero_data off
float s_maxLife = 100.0f;
#pragma explicit_zero_data on
float s_minLifeBias = 0.0f;
#pragma explicit_zero_data off
float s_maxLifeBias = 100.0f;
float s_minRotate = -180.0f;
float s_maxRotate = 180.0f;

// 0x80044B78
IRender* CreateIPfx(GameObject* a_object, PartData* a_data) {
    IPfx* part = (IPfx*)MemAlloc(sizeof(IPfx), 0);
    new (part) IPfx(0);
    if (!part->Setup(a_object, a_data)) {
        part->~IPfx();
        MemFree(part);
        part = 0;
    }
    return part;
}

// 0x80044C10
IPfx::IPfx(GameObject* a_object) : IRenderModel(a_object, UPDATE_IN_SHOWN_ZONE) {
    m_isRunning = true;
    m_needsWarmUp = false;
    m_warmsUp = false;
    m_isEmitting = true;
    m_randomStart = false;
    m_isOneShot = false;
    m_isWindFollower = false;
    m_trailLength = 0;
}

// 0x80044CFC
bool IPfx::Setup(GameObject* a_object, PartData* a_data) {
    if (!SetupModel(a_object, a_data)) {
        return false;
    }
    IPfxData* data = (IPfxData*)a_data;
    m_needsWarmUp = data->m_warmsUp != 0;
    m_warmsUp = m_needsWarmUp;
    m_isEmitting = data->m_isEmitting != 0;
    m_isRunning = m_isEmitting;
    m_randomStart = data->m_randomStart != 0;
    m_isOneShot = data->m_isOneShot != 0;
    m_trailLength = data->m_trailLength;
    m_srcBlend = data->m_srcBlend;
    m_destBlend = data->m_destBlend;
    return true;
}

// 0x80044DD8
void IPfx::Release() {
    this->~IPfx();
    MemFree(this);
}

// 0x80044E1C
// Warms an atomic's emitter up, or just restarts it
static RpAtomic* WarmUpEmitter(RpAtomic* a_atomic, void* a_data) {
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        float step;
        IPfx* part = (IPfx*)a_data;
        ParticleEmitterStandard* settings =
            (ParticleEmitterStandard*)((char*)emitter +
                                       RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 1));
        float gap = settings->m_emissionGap + settings->m_emissionGapBias;
        float time = settings->m_life + settings->m_lifeVariation;
        time = time > gap ? time : gap;
        if (part->m_needsWarmUp) {
            if (part->m_randomStart) {
                time *= (rand() % 10000) / 10000.0f;
            }
            step = s_minWarmUpStep > gap ? s_minWarmUpStep : gap;
            time = time > gap ? time : gap;
            for (float elapsed = 0.0f; elapsed <= time; elapsed += step) {
                RpPrtStdAtomicUpdate(a_atomic, &step);
                part->OnStepped();
            }
            settings->m_nextEmitTime = 0.0f;
            settings->m_time = 0.0f;
            settings->m_lastEmitTime = 0.0f;
        } else {
            step = 0.0f;
            emitter->m_flags &= ~0x18;
            RpPrtStdAtomicUpdate(a_atomic, &step);
            emitter->m_flags |= 0x18;
        }
    }
    return a_atomic;
}

// 0x80044FD8
void IPfx::WarmUp(bool a_restart) {
    if (a_restart) {
        m_needsWarmUp = m_warmsUp;
    }
    RpClumpForAllAtomics(GetClump(), WarmUpEmitter, this);
}

// 0x80045038
bool IPfx::Activate() {
    if (IRenderModel::Activate()) {
        SetEmitting(m_isEmitting);
        int trailLength = m_trailLength;
        if (trailLength != 0) {
            SetClumpTrailLength(GetClump(), trailLength);
        }
        RpClumpForAllAtomics(GetClump(), WarmUpEmitter, this);
        SetClumpEmitterBlend(GetClump(), m_srcBlend, m_destBlend);
        return true;
    }
    return false;
}

// 0x80045108
void IPfx::Deactivate() {
    IRenderModel::Deactivate();
}

// What StepEmitter works with
struct IPfxStep {
    /* 0x00 */ IPfx* m_part;
    /* 0x04 */ float m_dt;
    /* 0x08 */ int m_emitterCount;
    /* 0x0C */ int m_emptyCount;  // emitters with no particles left
};

static inline ParticleEmitterPTank* GetPTankProps(ParticleEmitter* a_emitter) {
    int offset = RpPrtStdPropTabGetPropOffset(a_emitter->m_class->m_properties, 6);
    return (ParticleEmitterPTank*)((char*)a_emitter + offset);
}

static inline RpPTankAtomicExtPrv* GetPTankData(RpAtomic* a_atomic) {
    return *(RpPTankAtomicExtPrv**)((char*)a_atomic + _rpPTankAtomicDataOffset);
}

// 0x80045128
// Steps an atomic's emitter, and keeps its particles' rotations within -pi to pi
static RpAtomic* StepEmitter(RpAtomic* a_atomic, void* a_data) {
    IPfxStep* step = (IPfxStep*)a_data;
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        step->m_emitterCount++;
        if (step->m_part->m_isOneShot && step->m_part->m_isEmitting) {
            ParticleEmitterStandard* settings = GetStandard(emitter);
            if (settings->m_nextEmitTime && settings->m_time + step->m_dt >= settings->m_nextEmitTime) {
                step->m_part->m_isEmitting = false;
            }
        }
        if (!step->m_part->m_isEmitting) {
            emitter->m_flags &= ~8;
        }
        RpPrtStdAtomicUpdate(a_atomic, &step->m_dt);
        int offset = RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6);
        if (offset != -1) {
            ParticleEmitterPTank* ptank = (ParticleEmitterPTank*)((char*)emitter + offset);
            RpPTankLockStruct lock;
            // RenderWare's lock flags: the rotations
            if (RpPTankAtomicLock(ptank->m_atomic, &lock, 0x20, 0x80000000)) {
                int count = (*(RpPTankAtomicExtPrv**)((char*)ptank->m_atomic + _rpPTankAtomicDataOffset))->actPCount;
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
                RpPTankAtomicUnlock(ptank->m_atomic);
            }
        }
        if (!step->m_part->m_isEmitting) {
            emitter->m_flags |= 8;
#if AVOID_UB
            // without a PTank the offset is -1: there's no particle count to read
            if (offset == -1 || GetPTankData(GetPTankProps(emitter)->m_atomic)->actPCount == 0)
#else
            if (GetPTankData(GetPTankProps(emitter)->m_atomic)->actPCount == 0)
#endif
            {
                step->m_emptyCount++;
            }
        }
    }
    return a_atomic;
}

// 0x80045324
void IPfx::Update(float a_dt) {
    if (!g_animationPaused && m_enabled && (m_isOneShot || m_isRunning) && IRenderModel::m_clump != 0) {
        IPfxStep step;
        step.m_part = this;
        step.m_dt = a_dt;
        step.m_emitterCount = 0;
        step.m_emptyCount = 0;
        RpClumpForAllAtomics(GetClump(), StepEmitter, &step);
        if (!m_isEmitting && step.m_emptyCount == step.m_emitterCount) {
            m_isRunning = false;
            if (m_isOneShot) {
                // A one shot that's done: the world frees the object
                World* world = IComponent::m_owner->m_world;
                GameObjectHandle handle(IComponent::m_owner);
                if (world->m_destroyQueue.Find(handle) == -1) {
                    world->m_destroyQueue.Add(handle);
                }
            }
        }
        OnStepped();
    }
}

// 0x800454B4
bool IPfx::PrepareDraw() {
    return IRenderModel::PrepareDraw();
}

// 0x800454D4
void IPfx::SetEmitting(bool a_isEmitting) {
    m_isEmitting = a_isEmitting;
    if (m_isEmitting) {
        m_isRunning = true;
    }
}

// 0x800454FC
static RpAtomic* CollectEmitters(RpAtomic* a_atomic, void* a_data) {
    if (RpPrtStdAtomicGetEmitter(a_atomic) != 0) {
        ((Array<RpAtomic*>*)a_data)->Add(a_atomic);
    }
    return a_atomic;
}

static inline IPfx* GetEffect(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && object->m_render != 0 && object->m_render->GetType() == 4) {
        return static_cast<IPfx*>(object->m_render);
    }
    return 0;
}

// The settings of the first atomic with an emitter
static inline ParticleEmitterStandard* GetFirstStandard(const Array<RpAtomic*>& a_atomics) {
    return GetStandard(RpPrtStdAtomicGetEmitter(a_atomics.m_data[0]));
}

static inline void SetEmissionParams(IPfx* a_part, int a_rate, int a_rateBias, float a_gap,
                                     float a_gapBias) {
    Array<RpAtomic*> atomics;
    RpClumpForAllAtomics(a_part->GetClump(), CollectEmitters, &atomics);
    for (unsigned int i = 0; i < atomics.m_size; i++) {
        ParticleEmitterStandard* settings = GetStandard(RpPrtStdAtomicGetEmitter(atomics.m_data[i]));
        settings->m_emissionRate = a_rate;
        settings->m_emissionRateBias = a_rateBias;
        settings->m_emissionGap = a_gap;
        settings->m_emissionGapBias = a_gapBias;
    }
}

static inline void SetVelocity(IPfx* a_part, float a_vel, float a_velBias) {
    Array<RpAtomic*> atomics;
    RpClumpForAllAtomics(a_part->GetClump(), CollectEmitters, &atomics);
    for (unsigned int i = 0; i < atomics.m_size; i++) {
        ParticleEmitterStandard* settings = GetStandard(RpPrtStdAtomicGetEmitter(atomics.m_data[i]));
        settings->m_velocity = a_vel;
        settings->m_velocityBias = a_velBias;
    }
}

static inline void SetLife(IPfx* a_part, float a_life, float a_lifeBias) {
    Array<RpAtomic*> atomics;
    RpClumpForAllAtomics(a_part->GetClump(), CollectEmitters, &atomics);
    for (unsigned int i = 0; i < atomics.m_size; i++) {
        ParticleEmitterStandard* settings = GetStandard(RpPrtStdAtomicGetEmitter(atomics.m_data[i]));
        settings->m_life = a_life;
        settings->m_lifeVariation = a_lifeBias;
    }
}

static inline void SetDirection(IPfx* a_part, const RwV3d* a_dir, const RwV3d* a_dirBias) {
    Array<RpAtomic*> atomics;
    RpClumpForAllAtomics(a_part->GetClump(), CollectEmitters, &atomics);
    for (unsigned int i = 0; i < atomics.m_size; i++) {
        ParticleEmitterStandard* settings = GetStandard(RpPrtStdAtomicGetEmitter(atomics.m_data[i]));
        settings->m_direction = *a_dir;
        settings->m_directionBias = *a_dirBias;
    }
}

static inline void SetGlobalParams(IPfx* a_part, float a_rotate, const RwV3d* a_force) {
    Array<RpAtomic*> atomics;
    RpClumpForAllAtomics(a_part->GetClump(), CollectEmitters, &atomics);
    for (unsigned int i = 0; i < atomics.m_size; i++) {
        ParticleEmitterStandard* settings = GetStandard(RpPrtStdAtomicGetEmitter(atomics.m_data[i]));
        settings->m_globalRotate = 3.1415927f * a_rotate / 180.0f;
        settings->m_force = *a_force;
    }
}

// Named after their script functions (real); the gmf prefix is made up

// 0x80045578
// IPfxSetEmitting(on = 1)
int gmfIPfxSetEmitting(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        GM_INT_PARAM(on, 0, 1);
        part->SetEmitting(on != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045678
// IPfxGetEmitting()
int gmfIPfxGetEmitting(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        a_thread->PushInt(part->m_isEmitting != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045754
// IPfxSetEmissionParams(rate, rateBias, gap, gapBias)
int gmfIPfxSetEmissionParams(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(4);
        GM_CHECK_INT_PARAM(rate, 0);
        GM_CHECK_INT_PARAM(rateBias, 1);
        GM_CHECK_FLOAT_PARAM(gap, 2);
        GM_CHECK_FLOAT_PARAM(gapBias, 3);
        rate = Clamp(rate, s_minRate, s_maxRate);
        rateBias = Clamp(rateBias, s_minRateBias, s_maxRateBias);
        gap = Clamp(gap, s_minGap, s_maxGap);
        gapBias = Clamp(gapBias, s_minGapBias, s_maxGapBias);
        SetEmissionParams(part, rate, rateBias, gap, gapBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045A24
// IPfxGetEmissionParams(): returns them in a table
int gmfIPfxGetEmissionParams(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        int rate;
        int rateBias;
        float gap;
        float gapBias;
        {
            Array<RpAtomic*> atomics;
            RpClumpForAllAtomics(part->GetClump(), CollectEmitters, &atomics);
            ParticleEmitterStandard* settings = GetFirstStandard(atomics);
            rate = settings->m_emissionRate;
            rateBias = settings->m_emissionRateBias;
            gap = settings->m_emissionGap;
            gapBias = settings->m_emissionGapBias;
        }
        gmTableObject* table = a_thread->PushNewTable();
        table->Set(g_scriptMachine, "emissionRate", gmVariable(rate));
        table->Set(g_scriptMachine, "emissionRateBias", gmVariable(rateBias));
        table->Set(g_scriptMachine, "emissionGap", gmVariable(gap));
        table->Set(g_scriptMachine, "emissionGapBias", gmVariable(gapBias));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045C38
// IPfxSetPrtInitVel(vel, velBias)
int gmfIPfxSetPrtInitVel(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(vel, 0);
        GM_CHECK_FLOAT_PARAM(velBias, 1);
        vel = Clamp(vel, s_minVel, s_maxVel);
        velBias = Clamp(velBias, s_minVelBias, s_maxVelBias);
        SetVelocity(part, vel, velBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80045E98
// IPfxGetPrtInitVel(): returns them in a table
int gmfIPfxGetPrtInitVel(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        float vel;
        float velBias;
        {
            Array<RpAtomic*> atomics;
            RpClumpForAllAtomics(part->GetClump(), CollectEmitters, &atomics);
            ParticleEmitterStandard* settings = GetFirstStandard(atomics);
            vel = settings->m_velocity;
            velBias = settings->m_velocityBias;
        }
        gmTableObject* table = a_thread->PushNewTable();
        table->Set(g_scriptMachine, "vel", gmVariable(vel));
        table->Set(g_scriptMachine, "velBias", gmVariable(velBias));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004604C
// IPfxSetPrtLife(life, lifeBias)
int gmfIPfxSetPrtLife(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(life, 0);
        GM_CHECK_FLOAT_PARAM(lifeBias, 1);
        life = Clamp(life, s_minLife, s_maxLife);
        lifeBias = Clamp(lifeBias, s_minLifeBias, s_maxLifeBias);
        SetLife(part, life, lifeBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800462AC
// IPfxGetPrtLife(): returns them in a table
int gmfIPfxGetPrtLife(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        float life;
        float lifeBias;
        {
            Array<RpAtomic*> atomics;
            RpClumpForAllAtomics(part->GetClump(), CollectEmitters, &atomics);
            ParticleEmitterStandard* settings = GetFirstStandard(atomics);
            life = settings->m_life;
            lifeBias = settings->m_lifeVariation;
        }
        gmTableObject* table = a_thread->PushNewTable();
        table->Set(g_scriptMachine, "life", gmVariable(life));
        table->Set(g_scriptMachine, "lifeBias", gmVariable(lifeBias));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046460
// IPfxSetPrtInitDir(dir, dirBias)
int gmfIPfxSetPrtInitDir(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, dir, 0);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, dirBias, 1);
        SetDirection(part, dir, dirBias);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046608
// IPfxGetPrtInitDir(): returns them in a table
int gmfIPfxGetPrtInitDir(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        RwV3d dir;
        RwV3d dirBias;
        {
            Array<RpAtomic*> atomics;
            RpClumpForAllAtomics(part->GetClump(), CollectEmitters, &atomics);
            ParticleEmitterStandard* settings = GetFirstStandard(atomics);
            dir = settings->m_direction;
            dirBias = settings->m_directionBias;
        }
        gmTableObject* table = a_thread->PushNewTable();
        table->Set(a_thread->GetMachine(), "dir", gmVariable(gmVector3_Create(a_thread->GetMachine(), &dir.x)));
        table->Set(a_thread->GetMachine(), "dirBias", gmVariable(gmVector3_Create(a_thread->GetMachine(), &dirBias.x)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800467DC
// IPfxSetPrtGlobalParams(rotate, force): rotate in degrees
int gmfIPfxSetPrtGlobalParams(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(rotate, 0);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, force, 1);
        rotate = Clamp(rotate, s_minRotate, s_maxRotate);
        SetGlobalParams(part, rotate, force);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046A04
// IPfxGetPrtGlobalParams(): returns them in a table
int gmfIPfxGetPrtGlobalParams(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        RwV3d force;
        float rotate;
        {
            Array<RpAtomic*> atomics;
            RpClumpForAllAtomics(part->GetClump(), CollectEmitters, &atomics);
            ParticleEmitterStandard* settings = GetFirstStandard(atomics);
            rotate = 180.0f * settings->m_globalRotate / 3.1415927f;
            force = settings->m_force;
        }
        gmTableObject* table = a_thread->PushNewTable();
        table->Set(g_scriptMachine, "globalRotate", gmVariable(rotate));
        table->Set(a_thread->GetMachine(), "force", gmVariable(gmVector3_Create(a_thread->GetMachine(), &force.x)));
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80046BD4
// IPfxSetOneShot(on)
int gmfIPfxSetOneShot(gmThread* a_thread) {
    IPfx* part = GetEffect(a_thread);
    if (part != 0) {
        GM_CHECK_NUM_PARAMS(1);
        GM_CHECK_INT_PARAM(on, 0);
        part->m_isOneShot = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_IPfxLib[] = {
    {"IPfxSetEmitting", gmfIPfxSetEmitting},
    {"IPfxGetEmitting", gmfIPfxGetEmitting},
    {"IPfxSetEmissionParams", gmfIPfxSetEmissionParams},
    {"IPfxGetEmissionParams", gmfIPfxGetEmissionParams},
    {"IPfxSetPrtInitVel", gmfIPfxSetPrtInitVel},
    {"IPfxGetPrtInitVel", gmfIPfxGetPrtInitVel},
    {"IPfxSetPrtLife", gmfIPfxSetPrtLife},
    {"IPfxGetPrtLife", gmfIPfxGetPrtLife},
    {"IPfxSetPrtInitDir", gmfIPfxSetPrtInitDir},
    {"IPfxGetPrtInitDir", gmfIPfxGetPrtInitDir},
    {"IPfxSetPrtGlobalParams", gmfIPfxSetPrtGlobalParams},
    {"IPfxGetPrtGlobalParams", gmfIPfxGetPrtGlobalParams},
    {"IPfxSetOneShot", gmfIPfxSetOneShot},
};

// 0x80046CBC
void BindIPfxLib(gmMachine* a_machine, gmType a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IPfxLib, ARRAY_SIZE(s_IPfxLib));
}
