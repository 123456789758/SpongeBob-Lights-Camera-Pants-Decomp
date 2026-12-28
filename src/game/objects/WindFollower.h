#ifndef GAME_WINDFOLLOWER_H
#define GAME_WINDFOLLOWER_H

// The file name is made up (the original's isn't known).
// WindFollower, a particle effect kept around the camera and blown by a named Wind, and
// IPfxWindFollower, its render part. The names are made up; unknown things keep address names.
// A leftover: no level places a WindFollower, and no script calls SetWind or GetWind.

#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/Module.h"
#include "engine/rendering/RenderSystem.h"
#include "engine/EngineTypes.h"
#include "engine/math/RwVector2d.h"
#include "engine/rendering/ParticleEmitter.h"
#include "engine/rendering/RwPTank.h"
#include "game/system/GameObjectType.h"

class Wind;
struct RpAtomic;
class gmMachine;
struct RpClump;

// An emitter's particle sizes, at their start and end
struct EmitterSizes {
    /* 0x00 */ RwV2d m_start;
    /* 0x08 */ RwV2d m_startVariance;
    /* 0x10 */ RwV2d m_end;
    /* 0x18 */ RwV2d m_endVariance;
};

extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*cb)(RpAtomic* atomic, void* data), void* data);
// The atomic's emitter (NULL if it has none), and where a property is in an emitter (-1 if it isn't)
ParticleEmitter* RpPrtStdAtomicGetEmitter(RpAtomic* atomic);
int RpPrtStdPropTabGetPropOffset(void* props, int id);
extern int _rpPTankAtomicDataOffset;
}

// An emitter's properties and the particle tank atomic's data
#define EMITTER_STANDARD(emitter) \
    ((ParticleEmitterStandard*)((char*)(emitter) + RpPrtStdPropTabGetPropOffset((emitter)->m_class->m_properties, 1)))
#define EMITTER_PTANK(emitter) \
    ((ParticleEmitterPTank*)((char*)(emitter) + RpPrtStdPropTabGetPropOffset((emitter)->m_class->m_properties, 6)))
#define PTANK_DATA(ptank) (*(RpPTankAtomicExtPrv**)((char*)(ptank) + _rpPTankAtomicDataOffset))

class WindFollower;
struct PartData;
struct WindFollowerData : public ObjectData {
    /* 0x60 */ PartData* m_effectData;  // of the render part; none if NULL
    /* 0x64 */ char m_settings[0x44];    // copied from 0x70 on
};

// Object type 0x27: RenderWare particle emitters in a clump, set up from the object's settings
class WindFollower : public GameObject {
public:
    WindFollower(const GameObjectHandle& a_handle, int a_type);
    virtual ~WindFollower();
    virtual bool Init(World* a_world, ObjectData* a_data);
    virtual void OnLoaded();
    // 0x800BA4CC
    virtual unsigned int GetType() {
        return GOT_WIND_FOLLOWER;
    }

    // The emitters' settings, copied from the data
    /* 0x70 */ float m_emitterWidth;  // half the width of the box the particles start in
    /* 0x74 */ float m_height;        // above the camera
    /* 0x78 */ float m_emitterDepth;  // and half its depth
    /* 0x7C */ int m_maxParticles;
    /* 0x80 */ float m_particleWidth;
    /* 0x84 */ float m_particleWidthVariance;
    /* 0x88 */ float m_particleHeight;
    /* 0x8C */ float m_particleHeightVariance;
    /* 0x90 */ float m_emissionGap;
    /* 0x94 */ float m_emissionGapBias;
    /* 0x98 */ int m_emissionRate;
    /* 0x9C */ int m_emissionRateBias;
    /* 0xA0 */ float m_velocity;
    /* 0xA4 */ float m_velocityBias;
    /* 0xA8 */ float m_particleLife;
    /* 0xAC */ float m_particleLifeVariance;
    /* 0xB0 */ const char* m_windName;
    /* 0xB4 */ Wind* m_wind;
};

// WindFollower's render part
class IPfxWindFollower : public IPfx {
public:
    IPfxWindFollower() : IPfx(0) {}
    virtual ~IPfxWindFollower();
    virtual bool SetUpFollower(GameObject* a_object, PartData* a_data);
    // Places the emitters and gives them the wind
    virtual bool PrepareDraw();

    /* 0x68 */ Array<ParticleEmitter*> m_emitters;
    /* 0x78 */ WindFollower* m_follower;
};

IPfxWindFollower* CreateIPfxWindFollower(WindFollower* a_object, PartData* a_data);
// Moves the clump to the camera, back along the wind
void PlaceWindFollower(IPfxWindFollower* a_part);

// Atomic callbacks: the first fills an Array<RpAtomic*>, the last an Array<ParticleEmitter*>
RpAtomic* CollectEmitterPTank(RpAtomic* a_atomic, void* a_data);
RpAtomic* OrthoNormalizeAtomic(RpAtomic* a_atomic, void* a_data);
RpAtomic* CollectEmitter(RpAtomic* a_atomic, void* a_data);

void BindWindFollowerLib(gmMachine* a_machine);

#endif
