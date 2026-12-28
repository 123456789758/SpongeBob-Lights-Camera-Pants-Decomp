#ifndef GAME_PARTICLETRAIL_H
#define GAME_PARTICLETRAIL_H

#include "engine/EngineTypes.h"
#include "game/rendering/RenderPass.h"  // RwEngineInstance
#include "engine/rendering/RwColor.h"
#include "engine/rendering/ParticleEmitter.h"
#include "engine/rendering/RwPTank.h"

// The file name is made up (the original's isn't known).
// The trail particles (ParticleTrail.cpp and SetParticleTrail.cpp): RenderWare particle emitters
// whose particles each keep their last positions, drawn as a ribbon. The names are made up; unknown
// ones keep their addresses.

// RenderWare's particle emitters (only the parts used): where each part of an emitter or of a
// particle is is found through its class's property table
struct RpAtomic;

struct ParticleClass {
    /* 0x00 */ int unk0[2];  // part of RenderWare's struct, not used here
    /* 0x08 */ int m_refCount;
    /* 0x0C */ int m_particleSize;  // in bytes
    /* 0x10 */ void* m_properties;
};

// A batch of particles, which follow it starting m_particleOffset bytes on
struct ParticleBatch {
    /* 0x00 */ ParticleBatch* m_next;
    /* 0x04 */ ParticleClass* m_particleClass;
    /* 0x08 */ unsigned int m_count;
    /* 0x0C */ int unkC;  // part of RenderWare's struct, not used here
    /* 0x10 */ int m_firstNew;
    /* 0x14 */ int m_particleOffset;
};

// One position in a particle's trail
struct TrailPoint {
    /* 0x00 */ RwV3d m_position;
    /* 0x0C */ RwRGBA m_color;
    /* 0x10 */ float m_width;  // half the ribbon's
};

// The properties the trails add: an emitter's trail length, and each particle's trail and the index
// in it that's written next
enum {
    PROPERTY_TRAIL_LENGTH = 0x3330,
    PROPERTY_TRAIL = 0x3331,
    PROPERTY_TRAIL_HEAD = 0x3332
};

// The callback tables of an emitter class and a particle class (an entry is one stage)
struct EmitterClassCallbacks {
    /* 0x00 */ void* m_callbacks[11];
};
struct ParticleClassCallbacks {
    /* 0x00 */ void* m_callbacks[7];
};

// RenderWare's particle classes and their property tables: only the calls the trails make
extern "C" {
ParticleEmitterClass* RpPrtStdEClassCreate();
ParticleClass* RpPrtStdPClassCreate();
void RpPrtStdEClassDestroy(ParticleEmitterClass* a_class);
void RpPrtStdPClassDestroy(ParticleClass* a_class);
void RpPrtStdEClassGetCallBack(ParticleEmitterClass* a_class, int* a_count,
                               EmitterClassCallbacks** a_callbacks);
void RpPrtStdEClassSetCallBack(ParticleEmitterClass* a_class, int a_count, EmitterClassCallbacks* a_callbacks);
void RpPrtStdEClassGetPropTab(ParticleEmitterClass* a_class, void** a_properties);
void RpPrtStdEClassSetPropTab(ParticleEmitterClass* a_class, void* a_properties);
void RpPrtStdPClassGetCallBack(ParticleClass* a_class, int* a_count,
                               ParticleClassCallbacks** a_callbacks);
void RpPrtStdPClassSetCallBack(ParticleClass* a_class, int a_count,
                               ParticleClassCallbacks* a_callbacks);
void RpPrtStdPClassGetPropTab(ParticleClass* a_class, void** a_properties);
void RpPrtStdPClassSetPropTab(ParticleClass* a_class, void* a_properties);
// A property table's number of properties, ids, offsets and sizes; one made from ids and sizes;
// one with more properties added
void RpPrtStdPropTabGetProperties(void* a_properties, int* a_count, int** a_ids, int** a_offsets,
                                  int** a_sizes);
void* RpPrtStdPropTabCreate(int a_count, int* a_ids, int* a_sizes);
void* RpPrtStdPropTabAppend(void* a_properties, int a_count, int* a_ids, int* a_sizes);
// Where a property is in an emitter or a particle (-1 if it has none)
int RpPrtStdPropTabGetPropOffset(void* a_properties, int a_id);
// Clears an emitter's particles
void ClearEmitterParticles(ParticleEmitter* a_emitter);
// Takes the trail's callbacks and properties off an emitter
ParticleEmitter* RemoveTrail(ParticleEmitter* a_emitter);
}

// The callbacks: they start the new particles' trails, add to the trails, and draw them
extern "C" {
ParticleEmitter* StartTrail(RpAtomic* a_atomic, ParticleEmitter* a_emitter);
ParticleBatch* UpdateTrail(ParticleEmitter* a_emitter, ParticleBatch* a_batch);
ParticleEmitter* RenderTrail(RpAtomic* a_atomic, ParticleEmitter* a_emitter);
}

#endif
