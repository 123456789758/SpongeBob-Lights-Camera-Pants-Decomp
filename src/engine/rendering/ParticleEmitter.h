#ifndef ENGINE_PARTICLEEMITTER_H
#define ENGINE_PARTICLEEMITTER_H

// The file name is made up (the original's isn't known).
// RenderWare's particle emitter and two of its properties (only the parts used). The names are made
// up, many after the keys of the IPfx script tables; unknown things keep their address names.

#include "engine/EngineTypes.h"
#include "engine/math/RwVector2d.h"
#include "engine/rendering/ParticleEmitterClass.h"
#include "engine/rendering/RwColor.h"

struct RpAtomic;
struct ParticleBatch;
struct ParticleClass;

struct ParticleEmitter {
    /* 0x00 */ ParticleEmitter* m_next;  // in a ring
    /* 0x04 */ unsigned int m_flags;  // RenderWare's: 8 makes new particles; 0x10 and 0x80 unknown
    /* 0x08 */ RpAtomic* m_atomic;
    /* 0x0C */ ParticleEmitterClass* m_class;
    /* 0x10 */ int m_batchCount;
    /* 0x14 */ int m_maxParticles;
    /* 0x18 */ ParticleClass* m_particleClass;
    /* 0x1C */ ParticleBatch* m_freeBatches;  // emptied ones, to use again
    /* 0x20 */ ParticleBatch* m_batches;
    /* 0x24 */ float m_radius;  // how far its particles reach
};

// An emitter's standard settings. A one shot stops short of m_nextEmitTime (when that isn't 0), so
// it emits once; m_time and the two emit times are set back to 0 after a warm up
struct ParticleEmitterStandard {
    /* 0x00 */ unsigned int m_randomSeed;
    /* 0x04 */ int m_maxParticles;
    /* 0x08 */ float m_time;
    /* 0x0C */ char unkC[4];   // part of RenderWare's struct, not used here
    /* 0x10 */ RwV3d m_force;  // on the particles
    /* 0x1C */ RwV3d m_spawnOffset;  // the middle of the box particles start in
    /* 0x28 */ RwV3d m_spawnHalfSize;  // half that box's size
    /* 0x34 */ float m_emissionGap;
    /* 0x38 */ float m_emissionGapBias;
    /* 0x3C */ float m_lastEmitTime;
    /* 0x40 */ float m_nextEmitTime;
    /* 0x44 */ int m_emissionRate;
    /* 0x48 */ int m_emissionRateBias;
    /* 0x4C */ float m_velocity;
    /* 0x50 */ float m_velocityBias;
    /* 0x54 */ float m_life;  // how long a particle lives
    /* 0x58 */ float m_lifeVariation;  // and how much longer it can
    /* 0x5C */ RwV3d m_direction;
    /* 0x68 */ RwV3d m_directionBias;
    /* 0x74 */ RwV2d m_particleSize;  // width and height
    /* 0x7C */ RwRGBA m_particleColor;  // of particles without colors of their own
    /* 0x80 */ float m_globalRotate;  // radians
};

// An emitter's particle tank
struct ParticleEmitterPTank {
    /* 0x00 */ unsigned int m_dataFlags;  // which of the tank's data arrays are used (not by the game's code)
    /* 0x04 */ int unk4;                  // for RpPTankAtomicCreate, meaning unknown
    /* 0x08 */ unsigned int m_particleCount;
    /* 0x0C */ int m_maxParticles;
    /* 0x10 */ char unk10[8];             // part of RenderWare's struct, not used here
    /* 0x18 */ RpAtomic* m_atomic;
};

#endif
